# Chip-8 Emulator

A CHIP-8 Emulator written in c++ with keyboard input, sound, and SDL3 for graphics.

![CHIP-8 demo](./assets/chip8.png)

## Install from release

Download the latest version from
[GitHub Releases](https://github.com/losthread/chip8-emulator/releases).

## Requirements

- A c++ 17 compiler (if you're building it from source)
- SDL3

### Installing SDL3

MacOS: (with Homebrew)

```bash
brew install sdl3 pkg-config
```

Linux: check your distro's pkg manager(apt search sdl3, pacman -Ss sdl3)
if its not packaged then you have to build SDL3 from source

```bash
git clone https://github.com/libsdl-org/SDL.git -b release-3.2.x
cd SDL
cmake -B build && cmake --build build
sudo cmake --install build
```

Windows: (With MinGW)

1. Install [MinGW](https://www.mingw-w64.org)
2. Download the SDL3 development libs from the [SDL3 releases page](https://github.com/libsdl-org/SDL/releases)
3. Extract SDL3 and configure it in your IDE

## Building and running

MacOS or Linux:

```bash
clang++ -std=c++17 emulator.cpp $(pkg-config --cflags --libs sdl3) -o chip8
or
g++ -std=c++17 emulator.cpp $(pkg-config --cflags --libs sdl3) -o chip8

./chip8 roms/<romname>.ch8
example: ./chip8 roms/PONG.ch8
```

Windows (minGW):

```powershell
g++ -std=c++17 emulator.cpp -I C:/SDL3/include -L C:/SDL3/lib/x64 -lSDL3 -o chip8.exe

copy C:\SDL3\lib\x64\SDL3.dll .

.\chip8.exe roms\<romname>.ch8
example .\chip8.exe roms\PONG.ch8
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

It doesn't have save, pause or reset and no stack overflow or underflow check.

## References

[High level guide to chip-8 emulator](https://tobiasvl.github.io/blog/write-a-chip-8-emulator/), is a really great resource for anyone who wants to start emulator development with chip-8.

## License

MIT
