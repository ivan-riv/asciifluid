#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <sys/ioctl.h>
#include <stdlib.h>
#include <math.h>
#include <X11/Xlib.h>
#include <signal.h>


typedef struct Complicated{ //x11 has a thingy named Complex lol
    double x;
    double y;
}complex_t;

typedef struct Particle{
    complex_t vel;
    complex_t acc;
    complex_t pos;
    int is_wall;
    int is_space;
    int index;
    char glyph;
    double density;
}particle_t;

typedef struct Simulation{
    int width;
    int height;
    particle_t *particles;
    size_t count;
    double viscosity;
}sim_t;

void step(double spent){
    double left = 1.0/24 - spent;
    if (left <= 0) return;
    struct timespec ts = {0, (long)(left*1e9)};
    nanosleep(&ts, NULL);
}

double now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

void update_time(double *tick, double *last_tick, double *dt){
    *last_tick=*tick;
    *tick=now();
    *dt=*tick-*last_tick;
}

Display *dpy;
Window win;

void init_window(){
    dpy = XOpenDisplay(NULL);
    if (!dpy) return;
    char *id = getenv("WINDOWID");
    if (id) win = strtoul(id, NULL, 10);
    else { int revert; XGetInputFocus(dpy, &win, &revert); }
    if (win <= 1) { XCloseDisplay(dpy); dpy = NULL; }
}

int get_window_pos(int *x, int *y){
    if (!dpy) return 0;
    Window child;
    return XTranslateCoordinates(dpy, win, DefaultRootWindow(dpy), 0, 0, x, y, &child);
}

void shake(sim_t *sim, double dvx, double dvy){
    for (int i=0; i<2*sim->height*sim->width; i++){
        particle_t *p = &sim->particles[i];
        if (p->is_space || p->is_wall) continue;
        p->vel.x -= dvx;
        p->vel.y -= dvy;
    }
}
volatile sig_atomic_t running = 1;
void stop(int sig){
    (void)sig;
    running = 0;
}


static int solid(const sim_t *sim, double x, double y){
    if (!(x>=0 && x<sim->width && y>=0 && y<2*sim->height)) return 0;
    return sim->particles[(size_t)y*sim->width + (size_t)x].is_wall;
}

static void move_particle(const sim_t *sim, particle_t *p, double dt){
    double dx = fmax(-4, fmin(4, p->vel.x*dt));
    double dy = fmax(-4, fmin(4, p->vel.y*dt));
    int hops = 1 + (int)(fmax(fabs(dx), fabs(dy))/0.5);
    dx /= hops; dy /= hops;
    for (int i=0; i<hops; i++){
        if (solid(sim, p->pos.x+dx, p->pos.y)) { p->vel.x *= -0.5; dx *= -0.5; }
        else p->pos.x += dx;
        if (solid(sim, p->pos.x, p->pos.y+dy)) { p->vel.y *= -0.5; dy *= -0.5; }
        else p->pos.y += dy;
    }
}

void update_particles(sim_t *sim,double dt){

    int n = 2*sim->height*sim->width;
    double viscostitty= sim->viscosity;


    int gw = sim->width/2 + 1, gh = sim->height + 1;
    int head[gh][gw], next[n];
    memset(head, -1, sizeof(head));
    for (int i=0; i<n; i++){
        particle_t *p = &sim->particles[i];
        if (p->is_space) continue;
        if (!(p->pos.x>=0 && p->pos.x<sim->width && p->pos.y>=0 && p->pos.y<2*sim->height)){
            p->is_space = 1;   //die
            continue;
        }
        int cx = p->pos.x/2, cy = p->pos.y/2;
        next[i] = head[cy][cx];
        head[cy][cx] = i;
    }


    //density asign
    for(int i=0;i<n;i++){
        particle_t *p = &sim->particles[i];
        if (p->is_space) continue;
        p->density = p->is_wall*9;
        int cx = p->pos.x/2, cy = p->pos.y/2;
        for (int gy=cy-1; gy<=cy+1; gy++)
        for (int gx=cx-1; gx<=cx+1; gx++){
            if (gx<0 || gx>=gw || gy<0 || gy>=gh) continue;
            for (int j=head[gy][gx]; j>=0; j=next[j]){
                particle_t *q = &sim->particles[j];
                if (q->is_space) continue;
                double dx = p->pos.x-q->pos.x;
                double dy = p->pos.y-q->pos.y;
                if (dx*dx + dy*dy >= 4) continue;
                double r = hypot(dx,dy);
                double w=r/2 -1;
                if (r<2){p->density+=w*w;}}
        }

    }
    //force
    for (int i=0; i<n; i++){
          particle_t *p = &sim->particles[i];
          if (p->is_space || p->is_wall) continue;
          p->acc.x = 0;
          p->acc.y = 1; //g
          int cx = p->pos.x/2, cy = p->pos.y/2;
          for (int gy=cy-1; gy<=cy+1; gy++)
          for (int gx=cx-1; gx<=cx+1; gx++){
              if (gx<0 || gx>=gw || gy<0 || gy>=gh) continue;
              for (int j=head[gy][gx]; j>=0; j=next[j]){

                  particle_t *q = &sim->particles[j];
                  if (q->is_space) continue;
                  double dx = p->pos.x-q->pos.x;
                  double dy = p->pos.y-q->pos.y;
                  if (dx*dx + dy*dy >= 4) continue;
                  double r= hypot(dx,dy);
                  double w =r/2 - 1;
                  if (r<2){
                      double push = (3-p->density - q->density)*4; //4 is a magic number :)
                      //technically so is 3 but thats part of the algorithm so like eh
                      p->acc.x += w*(dx*push + (p->vel.x - q->vel.x)*viscostitty)/p->density;
                      p->acc.y += w*(dy*push + (p->vel.y - q->vel.y)*viscostitty)/p->density;
              }}
          }
    }





//motion
    for(int y=0;y<2*sim->height;y++){
        for (int x=0;x<sim->width;x++){
            particle_t *p = &sim->particles[(size_t)y*sim->width + x];
            if (p->is_space || p->is_wall){
                continue;
            }
            p->vel.x+=p->acc.x/10 * dt;
            p->vel.y+=p->acc.y/10 *dt;
            move_particle(sim, p, dt);

        }
    }
}





void altscreen(){
    printf("\033[?1049h\033[2J\033[?25l");
    fflush(stdout);
}

void clear(){
printf("\033[2J\033[H");
}

void returnscreen(){
    printf("\033[?25h\033[?1049l");
    fflush(stdout);
}

sim_t initsimulation(char *file){
    sim_t sim;
    sim.height=0;
    sim.width=0;
    sim.viscosity=43110; //hello :D
    int potentialman=0;
    char *start=file;
    while(*file){
        if(*file=='\n'){
            potentialman=0;
            sim.height++;
        }
        else{
            potentialman++;
        }
        if(potentialman>sim.width) sim.width=potentialman;
        file++;
        if (sim.width==0){
            fprintf(stderr,"file empty\n");
            exit(1);
        }
    }
    if (*(file-1)!='\n') sim.height++;
    file=start;
    struct winsize ws;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws);
    int ox = 0, oy = 0;
    if (ws.ws_col > sim.width){
        ox = (ws.ws_col - sim.width) / 2;
        sim.width = ws.ws_col;
    }
    if (ws.ws_row > sim.height){
        oy = (ws.ws_row - sim.height) / 2;
        sim.height = ws.ws_row;
    }
    sim.particles=calloc(sim.width*2*sim.height,sizeof(particle_t)); //why is the syntax for calloc VERY EVER SO SLIGHTLY different than malloc ;-; shit pisses me off why cant they leave it the same
    if(!sim.particles){
        fprintf(stderr,"OOM\n");
        exit(1);
    }

    int x = 0, y = 0;
    int idx = 0;
    while (*file) {
        if (*file =='\n'){
            y++;
            x=0;
            file++;
            continue;
        }
        for(int yi=0; yi<2; yi++){
            particle_t *p=&sim.particles[(size_t)(((y+oy)*2+yi)*sim.width+x+ox)];
            p->pos.x=x+ox;
            p->pos.y=2*(y+oy)+yi;
            if (*file==' '){
                p->is_space=1;
            }
            if(*file=='#'){
                p->is_wall=1;
            }
            p->index=idx;
            p->glyph=*file;
            idx++;
        }

        x++;
        file++;
    }
    for (int i=0; i<sim.height*2*sim.width;i++){
        if (!sim.particles[i].glyph) {
            sim.particles[i].is_space = 1;
            sim.particles[i].glyph = ' ';
        }
    }
sim.count=idx;





return sim;

}

void render(sim_t sim, char *glyphs, int offx, int offy,double viscosity){
    int water[2*sim.height][sim.width+1];
    memset(water, 0, sizeof(water));
    char *liquid_color ="\033[38;5;214m";
    if(viscosity!=32 && viscosity!=9){
        liquid_color="\033[34m"; //mmmmmmmmm :P
    }

    for(int y=0;y<2*sim.height;y++){
        for (int x=0;x<sim.width;x++){
            particle_t *p = &sim.particles[(size_t)y*sim.width + x];
            if (p->is_space || p->is_wall){
                continue;
            }
            int px = p->pos.x;
            int py = p->pos.y;
            if (px>=0 && px<sim.width && py>=0 && py<2*sim.height){
                water[py][px] = 1;
            }
        }
    }


    char *last = NULL;
    printf("\033[?2026h");
    for (int y=0; y<sim.height;y++){
        printf("\033[%d;%dH", y+1+offy, offx+1);
        for (int x=0; x<sim.width; x++){
            particle_t *p = &sim.particles[(size_t)(y*2) * sim.width + x];
            char c;
            char *color="\033[0m";
            if (p->is_wall){
                c='#';
            }
            else{
                int tl = water[y*2][x];
                int tr = water[y*2][x+1];
                int bl= water[y*2+1][x];
                int br =water[y*2+1][x+1];
                int mask = (tl << 3) | (tr << 2) | (bl << 1) | br;
                c = glyphs[mask];
                color = liquid_color;
            }
            if (color == last){
                printf("%c", c);
            }
            else{
                printf("%s%c", color, c);
            }
            last = color;
        }
    }
    printf("\033[0m");
    printf("\033[?2026l");
    fflush(stdout);
}


char *readfile(const char *path) {
  FILE *f = fopen(path, "rb");
  if (f == NULL) {
    return NULL;
  }
  if (fseek(f, 0, SEEK_END) != 0) {
    fclose(f);
    return NULL;
  }
  long size = ftell(f);
  if (size < 0) {
    fclose(f);
    return NULL;
  }
  rewind(f);
  char *buf = malloc((size_t)size * sizeof(char) + 1);
  if (buf == NULL) {
    fclose(f);
    fprintf(stderr, "OOM\n");
    exit(1);
  }
  size_t n = fread(buf, 1, (size_t)size, f);
  if (n != (size_t)size) {
    free(buf);
    fclose(f);
    return NULL;
  }
  fclose(f);
  buf[size] = '\0';
  if(size==0){
      fprintf(stderr,"empty file?\n");
      exit(1);
  }
  return buf;
}

int main(int argc, char **argv){


    static char buf[1 << 20];
    setvbuf(stdout, buf, _IOFBF, sizeof buf); //last time I tried this display bs, stdout ran outta buffer ;-; this should fix it

    double last_tick;
    double tick;
    tick=now();
    last_tick=now();
    double dt=0;



    char *glyphs = " ,._`|//'\\|\\-\\/#";
    if (argc!=3){
        fprintf(stderr,"usage: %s --[water/honey] or -[w/h] file.txt\nbtw order matters, blame the author, he doesnt know how to implement non ordered args\n",argv[0]);
        exit(1);
    }
    char *file=readfile(argv[2]);
    if(file==NULL){
        fprintf(stderr,"error in reading file\n");
        exit(1);
    }
    sim_t sim=initsimulation(file);
    if(!strcmp(argv[1],"--water") ||!strcmp(argv[1],"-w")){
        sim.viscosity=8;
    }
    else if(!strcmp(argv[1],"--honey") ||!strcmp(argv[1],"-h")){
        sim.viscosity=32;
    }
    else if(!strcmp(argv[1],"--pee") ||!strcmp(argv[1],"-p")){         //secret flagggggggg
        sim.viscosity=9;
    }
    else{
        fprintf(stderr,"usage: %s --[water/honey] or -[w/h] file.txt\nbtw order matters, blame the author, he doesnt know how to implement non ordered args\n",argv[0]);
        exit(1);
    }



    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    int offx = (w.ws_col - sim.width) / 2;
    int offy = (w.ws_row - sim.height) / 2;
    if (offx < 0) {offx = 0;}
    if (offy < 0) {offy = 0;}

    init_window();
    double cw;
    if (w.ws_xpixel != 0){
        cw = (double)w.ws_xpixel / w.ws_col;
    }
    else{
        cw = 8;
    }
    double ch;
    if (w.ws_ypixel != 0){
        ch = (double)w.ws_ypixel / w.ws_row / 2;
    }
    else{
        ch = 8;
    }
    int wx=0, wy=0, oldx=0, oldy=0;
    double vx=0, vy=0;
    get_window_pos(&oldx, &oldy);


    altscreen();
    signal(SIGINT, stop);
    while(running){
        double start = now();
        render(sim,glyphs,offx,offy,sim.viscosity);

        double s = dt*24;
        if (s > 1) s = 1;
        if (s > 0 && get_window_pos(&wx, &wy)){
            double nvx = (wx-oldx)/cw/s, nvy = (wy-oldy)/ch/s;
            shake(&sim, fmax(-0.4, fmin(0.4, 2*(nvx-vx))), fmax(-0.4, fmin(0.4, nvy-vy)));  //magic number, dont change, or actually it may be changeable now idk
            vx = nvx; vy = nvy; oldx = wx; oldy = wy;
        }
        for (int k=0; k<4; k++) {update_particles(&sim, s/4);}

        step(now() - start);
        update_time(&tick,&last_tick,&dt);
    }
    returnscreen();
    return 0;
}
