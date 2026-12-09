/* 
  This is the only file the interpreter will have
  SDL will be used for graphics
  Author: Parth Naik
  Specification sof CHIP-8:
  1. Direct access to 4Kb RAM
  2. Display: 64 x 32 pixels monochrome white
  3. A "PC" program counter register to point to the current instruction in memory
  4. 16-bit index register called "I" to point at locatons in memory (I and PC can only address 12 bits)
  5. A stack for 16-bit addresses, which is used to call subroutines/funcs and return from them
  6. An 8-bit delay timer decrememnted at 60Hz until it reaches 0
  7. An 8-bit sound timer which is also like the delay timer but beeps till it reaches 0
  8. 16, 8-bit general purpose variable registers numbered 0 to F hex, called V0 to VF
  9. VF is also used as a flag register like carry flag etc.
  10. Built-in font, with sprite data representing 0 to F, each char 4px wide, 5px tall
*/

#include <iostream>

int main()
{
   

  return 0;
}