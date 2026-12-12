/**
 * This is the only file the emulator will have
 * Graphics by SDL3
 * @Author: Parth Naik
 * Specification sof CHIP-8:
 * 1. Direct access to 4Kb RAM
 * 2. Display: 64 x 32 display monochrome white
 * 3. A "PC" program counter register to point to the current instruction in memory
 * 4. 16-bit index register called "I" to point at locatons in memory (I and PC can only address 12 bits)
 * 5. A stack for upto 16 addresses, which is used to call subroutines/funcs and return from them
 * 6. An 8-bit delay timer decrememnted at 60Hz until it reaches 0
 * 7. An 8-bit sound timer which is also like the delay timer but beeps till it reaches 0
 * 8. 16, 8-bit general purpose variable registers numbered 0 to F hex, called V0 to VF
 * 9. VF is also used as a flag register like carry flag etc.
 * 10. Built-in font, with sprite data representing 0 to F, each char 4px wide, 5px tall
 */

#include <cstdint>
#include <cstddef>
#include <iterator>
#include <cstring>
#include <fstream>
#include <random>
#include <vector>
#include <cstdio>
#include <SDL3/SDL.h>

/**
 * The memory class contains:
 * 4KB of bytes
 * Built-in font at 0x050
 * Loads game/program ROMs at 0x200
 */
struct Memory
{
  // constants
  static constexpr std::size_t SIZE = 4096;
  static constexpr std::size_t FONT_BYTES = 80;
  static constexpr std::uint16_t FONT_START = 0x050;
  static constexpr std::uint16_t PROGRAM_START = 0x200;

  uint8_t data[SIZE] = {};

  // substitute each 1 bit with # and the patterns for hex nums on display form
  static constexpr uint8_t FONT_DATA[FONT_BYTES] = {
    0b11110000, 0b10010000, 0b10010000, 0b10010000, 0b11110000, // 0                eg: 0 1111 = '####', 1001 = '#  #'
    0b00100000, 0b01100000, 0b00100000, 0b00100000, 0b01110000, // 1                ####
    0b11110000, 0b00010000, 0b11110000, 0b10000000, 0b11110000, // 2                #  #
    0b11110000, 0b00010000, 0b11110000, 0b00010000, 0b11110000, // 3                #  #
    0b10010000, 0b10010000, 0b11110000, 0b00010000, 0b00010000, // 4                #  #
    0b11110000, 0b10000000, 0b11110000, 0b00010000, 0b11110000, // 5                ####
    0b11110000, 0b10000000, 0b11110000, 0b10010000, 0b11110000, // 6
    0b11110000, 0b00010000, 0b00100000, 0b01000000, 0b01000000, // 7
    0b11110000, 0b10010000, 0b11110000, 0b10010000, 0b11110000, // 8
    0b11110000, 0b10010000, 0b11110000, 0b00010000, 0b11110000, // 9
    0b11110000, 0b10010000, 0b11110000, 0b10010000, 0b10010000, // A
    0b11100000, 0b10010000, 0b11100000, 0b10010000, 0b11100000, // B
    0b11110000, 0b10000000, 0b10000000, 0b10000000, 0b11110000, // C
    0b11100000, 0b10010000, 0b10010000, 0b10010000, 0b11100000, // D
    0b11110000, 0b10000000, 0b11110000, 0b10000000, 0b11110000, // E
    0b11110000, 0b10000000, 0b11110000, 0b10000000, 0b10000000  // F
  };

  // clears the RAM and copies FONT to address 0x50
  void reset()
  {
    std::memset(data, 0, SIZE);
    std::memcpy(&data[FONT_START], FONT_DATA, FONT_BYTES);
  }

  /**
   * @param path to the .ch8 ROM program or game
   * @return true if read else false
   * size is checked for buffer overflow before writing to RAM
   * then loads a ROM file into RAM starting at address 0x200
   */
  bool loadROM(const char* path)
  {
    // read the file
    std::ifstream file(path, std::ios::binary);
    if (!file)
      return false;
    
    // get file size
    std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    // check for buffer overflow
    if (rom.size() > SIZE - PROGRAM_START)
      return false;

    // read the file data to 0x200
    std::memcpy(&data[PROGRAM_START], rom.data(), rom.size());
    return true;
  }
};


/**
 * Display buffer holds the 64x32 monochrome screen
 * Each pixel is one byte 1/0
 */
struct Display
{
  static constexpr int HEIGHT = 32;
  static constexpr int WIDTH = 64;

  uint8_t display[HEIGHT][WIDTH] = {};

  // turns every pixel 0
  void clear()
  {
    std::memset(display, 0, sizeof(display));
  }

  /**
   * XORs an n-row sprite into the screen at (vx, vy). Used by DXYN.
   * Returns true if any lit pixel was turned off (sets VF).
   */
  bool draw(uint8_t sprite[], int n, int vx, int vy)
  {
    bool collision = false;
    vx %= WIDTH;                       // starting position wraps
    vy %= HEIGHT;

    for (int row = 0; row < n; row++)
    {
      int py = vy + row;
      if (py >= HEIGHT)                // clip at bottom edge
        break;

      uint8_t bits = sprite[row];
      for (int col = 0; col < 8; col++)
      {
        int px = vx + col;
        if (px >= WIDTH)               // clip at right edge
          break;

        if (bits & (0x80 >> col))
        {
          uint8_t& pixel = display[py][px];
          if (pixel)
            collision = true;          // lit pixel turned off
          pixel ^= 1;
        }
      }
    }
    return collision;
  }
};


/**
 * Keypad holds the state of the 16 keys 0 -> F
 * true means they are currently being clicked
 */
struct Keypad
{
  static constexpr std::size_t KEY_COUNT = 16;

  bool keys[KEY_COUNT] = {};
  
  // unpress all keys set their values to false
  void reset()
  {
    std::memset(keys, false, sizeof(keys));
  }
};


/**
 * Stack holds 16 return addresses, used to call func/subroutines and return from them
 */
struct Stack
{
  static constexpr std::size_t MAX_SIZE = 16;
  
  uint16_t stack[MAX_SIZE] = {};
  std::size_t sp = 0;               // stack pointer points at current instruction executing

  /**
   * @param address is the address of the instruction in stack
   */
  void push(uint16_t address)
  {
    stack[sp++] = address;
  }

  /**
   * @return the value popped outta stack after executing
   */
  uint16_t pop()
  {
    return stack[--sp];
  }
};


/**
 * Holds the CHIP-8's registers and timers
 */
struct CPU
{
  // 16, 8 bit general purpose registers V0 -> VF. VF doubles as a flag register
  uint8_t V[16] = {};
  uint16_t I = 0;                   // Index register, points at mem. addresses
  uint16_t pc = 0x200;              // Program counter, points at current running program starting from 0x200
  uint8_t delay_timer = 0;          // delay timer counts down to 0 at 60Hz
  uint8_t sound_timer = 0;          // delay timer counts down to 0 at 60Hz while beeping

  // counts timers down, call 60 times per second
  void tick_timers()
  {
    if (delay_timer > 0)
      delay_timer--;
    if (sound_timer > 0)
      sound_timer--;
  }

  // runs one cpu cycle: fetch -> decode -> execute
  void cycle(Memory &memory, Display &display, Stack &stack, Keypad &keys)
  {
    // Fetch: read 2 bytes at pc and combine them into 16 bit opcode
    uint16_t opcode = (static_cast<uint16_t>(memory.data[pc & 0x0FFF]) << 8) | memory.data[(pc + 1) & 0x0FFF];

    // move to next 2 instructions
    pc += 2;

    /**
     * Decode separate fetched instructions
     * First nibble of opcode tells what kind of instruction it is
     * X - 2nd nibble used to look up one of registers (VX) V0 to VF
     * Y - 3rd nibble also used to look up one of registers (VY) V0 to VF
     * N - 4th nibble. 4 bit num
     * NN - 3rd and 4th nibbles. 8 bit num
     * NNN - 2nd, 3rd and 4th nibbles. 12 bit memory address
     */

    // mask the bits with 0 and preserve the ones with F
    // right shift so that nibbles go near LSB
    uint8_t  x   = (opcode & 0x0F00u) >> 8;
    uint8_t  y   = (opcode & 0x00F0u) >> 4;
    uint8_t  n   = opcode & 0x000Fu;
    uint8_t  nn  = opcode & 0x00FFu;
    uint16_t nnn = opcode & 0x0FFFu;

    // Execute: the first nibble tells the instruction family
    switch (opcode & 0xF000u)
    {
      case 0x0000:
        switch (opcode)
        {
          case 0x00E0:              // clear screen
            display.clear();
            break;
          
          case 0x00EE:              // return from subroutine
            pc = stack.pop();
            break;
        }
        break;                      // 0NNN (machine routine) ignored

      case 0x1000:                  // 1NNN: jump
        pc = nnn;
        break;

      case 0x2000:                  // 2NNN: call subroutine
        stack.push(pc);
        pc = nnn;
        break;

      case 0x3000:                  // 3XNN: skip if VX = NN
        if (V[x] == nn)
          pc += 2;
        break;
      
      case 0x4000:                  // 4XNN: skip if VX != NN
        if (V[x] != nn)
          pc += 2;
        break;
      
      case 0x5000:                  // 5XY0: skip if VX == VY
        if (V[x] == V[y])
          pc += 2;
        break;

      case 0x6000:                  // 6XNN: set VX
        V[x] = nn;
        break;

      case 0x7000:                  // 7XNN: add NN to VX
        V[x] += nn;
        break;
      
      case 0x8000:                  // ALU: arithematic and logical unit
        switch (n)
        {
          case 0x0:                 // 8XY0: VX = VY
            V[x] = V[y];
            break;

          case 0x1:                 // 8XY1: VX |= VY
            V[x] |= V[y];
            break;

          case 0x2:                 // 8XY2: VX &= VY
            V[x] &= V[y];
            break;

          case 0x3:                 // 8XY3: VX ^= VY
            V[x] ^= V[y];
            break;

          case 0x4: 
          {                        // 8XY4: VX += VY, and VF for carry
            uint16_t sum = V[x] + V[y];
            V[x] = sum & 0x00FFu;   // mask 1st and 2nd nibble
            V[15] = sum > 0x00FFu ? 1 : 0;
            break;
          }

          case 0x5: 
          {                        // 8XY5: VX -= VY, and VF 1 if no borrow 0 if borrow
            uint8_t borrow = (V[x] >= V[y]) ? 1 : 0;
            V[x] = static_cast<uint8_t>(V[x] - V[y]);
            V[15] = borrow;
            break;
          }

          case 0x6: 
          {                        // 8XY6: shift VX right, VF = bit shifted out
            uint8_t lsb = V[x] & 0x00000001;
            V[x] >>= 1;
            V[15] = lsb;
            break;
          }

          case 0x7: 
          {                        // 8XY7: VX = VY - VX and VF 1 if no borrow 0 if borrow
            uint8_t borrow = (V[y] >= V[x]) ? 1 : 0;
            V[x] = static_cast<uint8_t>(V[y] - V[x]);
            V[15] = borrow;
            break;
          }

          case 0xE: 
          {                        // 8XYE: shift VX left, VF = bit shifted out
            uint8_t msb = (V[x] >> 7) & 0x00000001;
            V[x] <<= 1;
            V[15] = msb;
            break;
          }
        }
        break;

      case 0x9000:                  // 9XY0: skip if VX != VY
        if (V[x] != V[y])
          pc += 2;
        break;

      case 0xA000:                  // ANNN: set I
        I = nnn;
        break;

      case 0xB000:                  // BNNN: jump to nnn + V0
        pc = nnn + V[0];
        break;

      case 0xC000: 
      {                             // CXNN: VX = random AND NN
        static std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> dist(0, 255);
        V[x] = dist(rng) & nn;
        break;
      }

      case 0xD000: 
      {                             // DXYN: draw n-row sprite at (VX, VY)
        // copy the sprite out of memory, wrapping the address
        uint8_t sprite[15];
        for (int i = 0; i < n; i++)
          sprite[i] = memory.data[(I + i) & 0x0FFF];

        V[0xF] = display.draw(sprite, n, V[x], V[y]) ? 1 : 0;
        break;
      }

      case 0xE000:                  // key input
        switch (nn)
        {
          case 0x9E:                // EX9E: skip if key VX is down
            if (keys.keys[V[x] & 0x0F])
              pc += 2;
            break;

          case 0xA1:                // EXA1: skip if key VX is up
            if (!keys.keys[V[x] & 0x0F])
              pc += 2;
            break;
        }
        break;

      case 0xF000:                  // timers, memory, and misc
        switch (nn)
        {
          case 0x07:                // FX07: VX = delay timer
            V[x] = delay_timer;
            break;

          case 0x0A: 
          {                         // FX0A: wait for a key, store it in VX
            bool pressed = false;
            for (int k = 0; k < 16; k++)
            {
              if (keys.keys[k])
              {
                V[x] = k;
                pressed = true;
                break;
              }
            }
            if (!pressed)
              pc -= 2;              // run this instruction again next cycle
            break;
          }

          case 0x15:                // FX15: delay timer = VX
            delay_timer = V[x];
            break;

          case 0x18:                // FX18: sound timer = VX
            sound_timer = V[x];
            break;

          case 0x1E:                // FX1E: I += VX
            I += V[x];
            break;

          case 0x29:                // FX29: I = address of the font digit in VX
            I = Memory::FONT_START + (V[x] & 0x0F) * 5;
            break;

          case 0x33:                // FX33: store VX as 3 decimal digits at I
            memory.data[I & 0x0FFF]       = V[x] / 100;
            memory.data[(I + 1) & 0x0FFF] = (V[x] / 10) % 10;
            memory.data[(I + 2) & 0x0FFF] = V[x] % 10;
            break;

          case 0x55:                // FX55: store V0 to VX in memory at I
            for (int i = 0; i <= x; i++)
              memory.data[(I + i) & 0x0FFF] = V[i];
            break;

          case 0x65:                // FX65: load V0 to VX from memory at I
            for (int i = 0; i <= x; i++)
              V[i] = memory.data[(I + i) & 0x0FFF];
            break;
        }
        break;
    }
  }
};


/**
 * Maps a PC keyboard key to a CHIP-8 key, using the usual 1234/QWER/ASDF/ZXCV layout
 * @return the CHIP-8 key 0 to F, or -1 if the key is not mapped
 */
int key_to_chip8(SDL_Keycode key)
{
  switch (key)
  {
    case SDLK_1: 
      return 0x1;
    case SDLK_2: 
      return 0x2;
    case SDLK_3: 
      return 0x3;
    case SDLK_4: 
      return 0xC;
    case SDLK_Q: 
      return 0x4;
    case SDLK_W: 
      return 0x5;
    case SDLK_E: 
      return 0x6;
    case SDLK_R: 
      return 0xD;
    case SDLK_A: 
      return 0x7;
    case SDLK_S: 
      return 0x8;
    case SDLK_D: 
      return 0x9;
    case SDLK_F: 
      return 0xE;
    case SDLK_Z: 
      return 0xA;
    case SDLK_X: 
      return 0x0;
    case SDLK_C: 
      return 0xB;
    case SDLK_V:
      return 0xF;
    default:
      return -1;
  }
}


int main(int argc, char *argv[])
{
  if (argc < 2)
  {
    std::fprintf(stderr, "usage: %s <rom.ch8>\n", argv[0]);
    return 1;
  }

  Memory memory;
  Display display;
  Stack stack;
  Keypad keys;
  CPU cpu;

  memory.reset();
  keys.reset();

  if (!memory.loadROM(argv[1]))
  {
    std::fprintf(stderr, "could not load ROM: %s\n", argv[1]);
    return 1;
  }

  // SDL: video for the window, audio for the beep
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
  {
    SDL_Log("SDL_Init failed: %s", SDL_GetError());
    return 1;
  }

  // window is 10x the CHIP-8 resolution so pixels are easy to see
  SDL_Window* window = SDL_CreateWindow("CHIP-8", Display::WIDTH * 10, Display::HEIGHT * 10, 0);
  SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, nullptr) : nullptr;
  SDL_Texture* texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, Display::WIDTH, Display::HEIGHT) : nullptr;
  if (!texture)
  {
    SDL_Log("SDL setup failed: %s", SDL_GetError());
    SDL_Quit();
    return 1;
  }
  SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);   // sharp pixels when stretched

  // audio: if no device is available, the emulator still runs silently
  SDL_AudioSpec spec{};
  spec.format = SDL_AUDIO_S16;
  spec.channels = 1;
  spec.freq = 44100;
  SDL_AudioStream* audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
  if (audio)
    SDL_ResumeAudioStreamDevice(audio);

  // CHIP-8 runs about 700 instructions/s, so about 12 per 60Hz frame
  const int CYCLES_PER_FRAME = 12;

  // beep settings: one frame is 1/60 second of audio, and the tone is 440 Hz
  const int SAMPLE_RATE = 44100;
  const int SAMPLES_PER_FRAME = SAMPLE_RATE / 60;
  const int HALF_PERIOD = SAMPLE_RATE / 440 / 2;
  int16_t beep[SAMPLES_PER_FRAME];
  int phase = 0;

  // pixels in the format the texture expects, filled from display each frame
  uint32_t pixels[Display::HEIGHT][Display::WIDTH];

  // target time for each frame, so the loop runs at 60 frames per second
  const Uint64 FRAME_NS = SDL_NS_PER_SECOND / 60;
  Uint64 nextFrame = SDL_GetTicksNS();

  bool running = true;
  while (running)
  {
    // handle window events and keyboard input
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
      if (event.type == SDL_EVENT_QUIT)
      {
        running = false;
      }
      else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
      {
        int key = key_to_chip8(event.key.key);
        if (key >= 0)
          keys.keys[key] = (event.type == SDL_EVENT_KEY_DOWN);
      }
    }

    // run several instructions
    for (int i = 0; i < CYCLES_PER_FRAME; i++)
      cpu.cycle(memory, display, stack, keys);

    // timers count down at 60Hz, so once per frame
    cpu.tick_timers();

    // beep while the sound timer is above 0, keeping the queue short
    if (audio && cpu.sound_timer > 0 && SDL_GetAudioStreamQueued(audio) < static_cast<int>(sizeof(beep)) * 2)
    {
      for (int i = 0; i < SAMPLES_PER_FRAME; i++)
      {
        beep[i] = (phase < HALF_PERIOD) ? 3000 : -3000;
        phase = (phase + 1) % (2 * HALF_PERIOD);
      }
      SDL_PutAudioStreamData(audio, beep, static_cast<int>(sizeof(beep)));
    }

    // convert 1 to white and 0 to black, then draw the texture stretched to the window
    for (int y = 0; y < Display::HEIGHT; y++)
      for (int x = 0; x < Display::WIDTH; x++)
        pixels[y][x] = display.display[y][x] ? 0xFFFFFFFF : 0x00000000;

    SDL_UpdateTexture(texture, nullptr, pixels, Display::WIDTH * static_cast<int>(sizeof(uint32_t)));
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, nullptr, nullptr);
    SDL_RenderPresent(renderer);

    // sleep till the next frame is due
    nextFrame += FRAME_NS;
    Uint64 now = SDL_GetTicksNS();
    if (now < nextFrame)
      SDL_DelayNS(nextFrame - now);
    else
      nextFrame = now;
  }

  if (audio)
    SDL_DestroyAudioStream(audio);

  SDL_DestroyTexture(texture);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return 0;
}