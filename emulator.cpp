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

  // CHIP-8 runs about 700 instructions per second, so about 12 per 60Hz frame
  const int CYLCES_PER_FRAME = 12;


  while (true)
  {
    // run several instructions
    for (int i = 0; i < CYLCES_PER_FRAME; i++)
      cpu.cycle(memory, display, stack, keys);

    // timers count down at 60Hz, so once per frame
    cpu.tick_timers();

    // SDL: handle window events and set keys.keys[] here
    // SDL: draw display.display to the window here
    // SDL: wait about 16 ms here so the loop runs at 60 frames per second
  }

  return 0;
}