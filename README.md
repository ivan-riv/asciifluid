# asciifluid

a simple terminal fluid interface inspired by endoh1.c <br>
this one however is not obfuscated and you can make it go wooshy wooshy by dragging your terminal window
its also pretty finnicky and prone to the fluid quantum tunneling out of walls if you go fast enough :)

# asciifluid

a simple terminal fluid interface inspired by endoh1.c <br>
this one however is not obfuscated and you can make it go wooshy wooshy by dragging your terminal window
its also pretty finnicky and prone to the fluid quantum tunneling out of walls if you go fast enough :)

## how to install

go to a desired directory and clone this repository

```console
git clone https://github.com/ivan-riv/fluidsim
```
install the required dependencies

```console
sudo pacman -S --needed gcc make libx11 #for archlinux(btw)
```

```console
sudo apt install build-essential libx11-dev libc6 #for debian/ubuntu i think... idk man figure it out ;-;
```

```console
sudo dnf install gcc make libX11-devel libX11 #for fedora
```

then to install it

```console
make install PREFIX=$HOME/.local
``` 
for a local install

```console
sudo make install
```
for a global install

after its done: 
```console
asciifluid --[water or honey] file.txt
```
you can use the test.txt file in this repo
