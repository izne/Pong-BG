# Pong-BG

Minimalistic Pong clone in C99, inspired by Bulgarian Resprom and AY-3-8500
Pong consoles from the late 1980s.

Single source file, zero external assets, one dependency: SDL2.

## Controls

| Key          | Action                              |
|--------------|--------------------------------------|
| W / S        | Player 1 (left) paddle up/down      |
| Up / Down    | Player 2 (right) paddle up/down     |
| SPACE / ENTER| Start game from title or game over  |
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

First to 15 points wins. The ball moves at a constant 300 px/s, like the
original chip.

## Gameplay

- The playing field is bounded by dashed top and bottom wall lines, as on the
  original hardware — the ball bounces off them.
- Paddles travel the full screen height but are clipped at the wall lines,
  exactly like the AY-3-8500.
- At game over the final score stays on screen and the winner's digits blink
  until SPACE / ENTER starts a new game.
- Optional speed mode: press T on the title or game-over screen to make the
  ball speed up by 10 px/s per paddle hit (up to 600 px/s). The window
  titlebar shows `[SPEED]` while it is active.

## Sound

Runtime-generated square waves via SDL2 audio (22050 Hz, 16-bit signed),
emulating the AY-3-8500 tone chip:

| Event        | Frequency | Duration |
|--------------|-----------|----------|
| Paddle hit   | ~976 Hz   | 32 ms    |
| Wall bounce  | ~488 Hz   | 32 ms    |
| Point scored | ~1950 Hz   | 32 ms    |

## License

Public domain. Do whatever you want.