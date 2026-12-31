CC = gcc

TARGET = asciifluid
SRC = main.c

PREFIX ?= /usr
BINDIR = $(PREFIX)/bin

CFLAGS = -O2 -Wall -Wextra
LDLIBS = -lm -lX11

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDLIBS)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all install uninstall clean
