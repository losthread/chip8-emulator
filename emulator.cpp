/**
 * This is the only file the interpreter will have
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
   * @param path path to the .ch8 ROM program or game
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

  // runs one cpu cycle: fetch -> decode -> execute
  void cycle()
  {
    return;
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
};


/**
 * Keypad holds the state of the 16 keys 0 -> F
 * true means they are currently being clicked
 */
struct Keypad
{
  static constexpr std::size_t KEY_COUNT = 16;

  bool keys[KEY_COUNT] = {};
  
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
  
  u_int16_t stack[MAX_SIZE] = {};
  std::size_t sp = 0;               // stack pointer points at current instruction executing

  /**
   * @param address is the address of the instruction in stack
   */
  void push(u_int16_t address)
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


int main()
{
  

  return 0;
}