CC=g++
INCLUDES=-I. -I..
LIBS=-L.
SOURCES=$(wildcard test/*.c)
SOURCES+=format.c shell.c libparser.c
FILES := $(subst .c,,$(SOURCES))

all: libvfs.so libparser.so $(FILES)

libvfs.so: vfs.c
	$(CC) -g -Wall -Wvla -Werror $(INCLUDES) -fPIC -c $< -o vfs.o
	$(CC) -shared -o $@ vfs.o

libparser.so: libparser.c
	$(CC) -g -Wall -Wvla -Werror $(INCLUDES) -fPIC -c $< -o libparser.o
	$(CC) -shared -o $@ libparser.o

shell: shell.c libvfs.so libparser.so
	$(CC) -g -Wall -Wvla -Werror $(INCLUDES) $(LIBS) -Wl,-rpath=. $< -o $@ -lvfs -lparser -lm -lreadline -lhistory

% :: %.c libvfs.so
	$(CC) -g -Wall -Wvla -Werror $(INCLUDES) $(LIBS) -Wl,-rpath=. $< -o $@ -lvfs -lm

clean:
	rm -f $(FILES) libvfs.so libparser.so libparser.o vfs.o