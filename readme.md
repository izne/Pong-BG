# Pong-BG

Minimalistic Pong clone in C99, inspired by Bulgarian Resprom and AY-3-8500
Pong consoles from the late 1980s.

Single source file, zero external assets, one dependency: SDL2.

Two variants:
- **pong.c** — standard clean Pong
- **pongt.c** — retro TV variant with CRT artifacts and 7-segment digits

## Controls

### pong.c

| Key          | Action                              |
|--------------|--------------------------------------|
| W / S        | Player 1 (left) paddle up/down      |
| Up / Down    | Player 2 (right) paddle up/down     |
| SPACE / ENTER| Start game from title or game over  |
| ESCAPE       | Quit                                |

### pongt.c

| Key          | Action                              |
|--------------|--------------------------------------|
| W / S        | Player 1 (left) paddle up/down      |
| Up / Down    | Player 2 (right) paddle up/down     |
| ESCAPE       | Quit                                |

## Building

### Prerequisites

Install SDL2 development libraries:

**MSYS2 (MinGW64):**
```sh
pacman -S mingw-w64-x86_64-SDL2
```

**Ubuntu/Debian:**
```sh
sudo apt install libsdl2-dev
```

**macOS (Homebrew):**
```sh
brew install sdl2
```

### Compile

**MSYS2 / MinGW64:**
```sh
gcc pong.c -o pong.exe $(sdl2-config --cflags --libs) -lm
```

**Linux:**
```sh
gcc pong.c -o pong $(pkg-config --cflags --libs sdl2) -lm
```

**macOS:**
```sh
clang pong.c -o pong $(sdl2-config --cflags --libs) -lm
```

**MSVC (Developer Command Prompt):**
```sh
cl pong.c /link SDL2.lib SDL2main.lib /SUBSYSTEM:CONSOLE
```

Or use the Makefile:
```sh
make
```

### Runtime

Copy `SDL2.dll` next to the exe before running (Windows/MSYS2):

```sh
cp /mingw64/bin/SDL2.dll .
```

## Run

```sh
./pong
```

## Rules

First to 15 points wins. Ball speeds up with each hit.

## License

Public domain. Do whatever you want.
