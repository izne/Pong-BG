# Pong-BG Technical Specifications

## Overview

Pong-BG is a minimalistic Pong clone written in C99, inspired by the Bulgarian
Resprom and AY-3-8500-based Pong consoles of the late 1980s. Single-file
implementation, zero external assets, one dependency: SDL2.

Two variants ship in this repo:
- **pong.c** — standard clean Pong (black/white, bitmap digits)
- **pongt.c** — retro TV variant (320×240 logical, 7-segment digits, CRT artifacts)

## Language & Standards

- C99 (ISO/IEC 9899:1999)
- No compiler extensions relied upon
- No C++ features

## Dependencies

- SDL2 >= 2.0.0 (runtime and development headers)
- C99-capable compiler: GCC (MinGW), Clang, or MSVC

---

## pong.c — Standard Variant

### Display

- Window: 640×480 pixels, 4:3 aspect ratio
- Window title: `Респром Гейм 2 (AY-3-8500)` (Bulgarian Cyrillic)
- Background: black (#000000)
- Foreground: white (#FFFFFF)
- All rendering via `SDL_RenderFillRect` (no textures, no sprites, no fonts)

### Digit Rendering

Digits 0–9 rendered using 3×5 cell bitmap grid scaled by factor of 4,
producing 12×20 pixel digits on screen. Score digits use a separate scale
factor of 12 (36×60 pixels). No font files or SDL_ttf required.

### Game Objects

**Paddles:**
- Width: 14 pixels
- Height: 54 pixels
- Speed: 300 pixels/second
- Left paddle: x = 76 (PADDLE_MARGIN)
- Right paddle: x = 550 (640 − 76 − 14)
- Movement: vertical only, clamped to screen bounds

**Ball:**
- Size: 10×10 pixels
- Initial speed: 300 px/s
- Max speed: 600 px/s
- Speed increase: +10 px/s per paddle hit
- Spawn: center of screen (320, 240)
- Bounce angle: continuous based on paddle hit position (±45° max)

### Center Line

Dashed vertical line at x = 319, 30 segments of 6×10 pixels, evenly spaced.

### Score Display

3×5 bitmap digits scaled to 36×60 pixels, anchored next to the center net,
growing outward away from center as score reaches double digits.

### Game Rules

- Win condition: first to 15 points
- Ball respawns at center after each point
- 1-second pause between points (ST_SCORE)
- 2-second pause at game over (ST_OVER) before returning to title
- Serve direction: toward player who was scored on

### Game States

| State     | Description                                       |
|-----------|---------------------------------------------------|
| ST_TITLE  | Title screen ("PONG" + blinking ball), wait for input |
| ST_PLAY   | Active gameplay                                   |
| ST_SCORE  | 1-second pause after point scored                 |
| ST_OVER   | Winner display, 2-second pause, return to title   |

### Input

| Key          | Action                              |
|--------------|--------------------------------------|
| W / S        | Player 1 (left) paddle up/down      |
| Up / Down    | Player 2 (right) paddle up/down     |
| SPACE/ENTER  | Start game from title or game over  |
| ESCAPE       | Quit                                |

### Audio

- SDL2 audio subsystem, 22050 Hz, 8-bit mono
- Square wave synthesis, no external audio files
- Three sound effects:
  - **Paddle hit**: 440 Hz, 32 ms
  - **Wall bounce**: 220 Hz, 32 ms
  - **Scored**: descending sweep 300→150 Hz, 58 ms

---

## pongt.c — Retro TV Variant

### Display

- Logical resolution: 320×240 (rendered to 640×480 window via `SDL_RenderSetLogicalSize`)
- Window title: `Респром Гейм` (Bulgarian Cyrillic)
- Background: dark CRT tint (12, 10, 18)
- Every rendered object has a right-side video-shift shadow artifact (dark offset)
- Dotted horizontal boundary lines at y = 24 and y = 216
- Dotted vertical center net

### Game Objects

**Paddles:**
- Width: 6 pixels
- Height: 28 pixels
- Speed: 180 px/s
- Left paddle: x = 35
- Right paddle: x = 279 (320 − 35 − 6)
- Constrained to play field bounds (y = 26 to y = 186)

**Ball:**
- Size: 6×6 pixels
- Initial speed: 160 px/s
- Max speed: 350 px/s
- Speed increase: +15 px/s per paddle hit
- On serve, ball has a slight random Y velocity (±60 px/s)

### Paddle Bounce

3-zone discrete reflection mimicking vintage chip behavior:
- **Outer edge** (rel > 0.65): sharp deflection (110% of 45°)
- **Center** (rel < 0.20): flat deflection (15% of 45°)
- **Normal** zone: medium deflection (40% of 45°)

### Score Display

Hardware 7-segment digit rendering with right-side shadow artifact.
Digit size: 16×36 pixels (4 px wide segments, 16 px tall).

### Behavior Differences from pong.c

- Game starts immediately in ST_PLAY on launch (no title screen wait)
- ST_OVER auto-restarts game after 2 seconds (no manual start needed)
- Ball is visible during ST_SCORE pause (continues rendering at center)
- No SPACE/ENTER start — game runs automatically

### Input

| Key          | Action                          |
|--------------|---------------------------------|
| W / S        | Player 1 (left) paddle up/down |
| Up / Down    | Player 2 (right) paddle up/down |
| ESCAPE       | Quit                            |

---

## Architecture

Single source file per variant. All state in a stack-allocated `Game` struct.
No dynamic allocation beyond SDL internals. Audio buffers are static arrays
(~700–1300 bytes each). Frame timing: manual SDL_Delay at ~60 FPS.
