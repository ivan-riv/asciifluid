# asciifluid

a simple terminal fluid sim inspired by endoh1.c <br>
this one however is not obfuscated and you can make it go wooshy wooshy by dragging your terminal window

## how to install

go to a desired directory and clone this repository

```console
git clone https://github.com/ivan-titor/asciifluid
```
install the required dependencies

for archlinux(btw)

```console
sudo pacman -S --needed gcc make libx11 
```

for ubuntu/debian

```console
sudo apt install build-essential libx11-dev 
```
for fedora

```console
sudo dnf install gcc make libX11-devel libX11
```

then to install it

```console
sudo make install
```
after its done: 
```console
asciifluid --water foo.txt
```
```console
asciifluid --honey foo.txt
```
you can use the test.txt file in this repo
