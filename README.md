# Chip-8 Emulator

A CHIP-8 Emulator written in c++ with keyboard input, sound, and SDL3 for graphics.

![CHIP-8 demo](./assets/chip8.png)

## Features

- All 35 CHIP-8 opcodes (except 0NNN as it is for borderline ancient hardware)
- 4KB RAM with built-in HEX font at 0x50
- 64x32 black and white display, scaled to 640x320 window
- 16-bit keypad mapped to the 4 leftmost rows and columns of a QWERTY keyboard
- Delay and sound timers at 60Hz
- Sounds timer beeps (with a 440Hz square wave)

## Install from release

Download the latest version from
[GitHub Releases](https://github.com/losthread/chip8-emulator/releases).

Choose the binary for your platform:

| Platform | Download |
| --- | --- |
| macOS (Apple Silicon) | `chip8-macos-arm64` |
| Linux (x86_64) | `chip8-linux-x86_64` |
| Windows (x86_64) | `chip8-windows-x86_64.exe` |

## Requirements

- A c++ 17 compiler
- SDL3

### Installing SDL3

MacOS: (homebrew)

```bash
brew install sdl3 pkg-config
```

Linux: check your distro's pkg manager(apt search sdl3, pacman -Ss sdl3)
if its not packaged then build SDL3 from source

```bash
git clone https://github.com/libsdl-org/SDL.git -b release-3.2.x
cd SDL
cmake -B build && cmake --build build
sudo cmake --install build
```

Windows: download the SDL3 development package from the [SDL releases page](https://github.com/libsdl-org/SDL/releases) and link it in your IDE or build setup.

## Building from source

MacOS or Linux:

```bash
clang++ -std=c++17 emulator.cpp $(pkg-config --cflags --libs sdl3) -o chip8
or
g++ -std=c++17 emulator.cpp $(pkg-config --cflags --libs sdl3) -o chip8
```

Windows (minGW):

```bat
g++ -std=c++17 emulator.cpp -I C:/SDL3/include -L C:/SDL3/lib/x64 -lSDL3 -o chip8.exe
copy C:\SDL3\lib\x64\SDL3.dll .
chip8.exe ibm.ch8
```

## Running

### After installing a released build

```bash
./<build_path> <path_to_rom>/<romname>.ch8
```

### After building from source

```bash
./chip8 roms/<romname>.ch8
```

## Controls

```text
Keyboard        CHIP-8 keypad
1 2 3 4    →    1 2 3 C
Q W E R    →    4 5 6 D
A S D F    →    7 8 9 E
Z X C V    →    A 0 B F
```

## Limitations

- no save, pause, reset
- no stack overflow/underflow checks

## Reference (high level guide without any code snippets)

https://tobiasvl.github.io/blog/write-a-chip-8-emulator/ is a really great resource for anyone who wants to start emulator development with chip-8. It has a really great overview on a CPU works internally.

## License

MIT
