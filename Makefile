CC ?= gcc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra

SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
SDL_LIBS := $(shell sdl2-config --libs 2>/dev/null)

ifeq ($(SDL_CFLAGS),)
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null)
SDL_LIBS := $(shell pkg-config --libs sdl2 2>/dev/null)
endif

ifeq ($(OS),Windows_NT)
EXE := pong.exe
else
EXE := pong
endif

all: $(EXE)

$(EXE): pong.c
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -o $@ $< $(SDL_LIBS) -lm

clean:
	rm -f $(EXE)

.PHONY: all clean
