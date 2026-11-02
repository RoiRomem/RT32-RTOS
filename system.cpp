#include <cstdint>

#define SCB_SHPR3_PENDSV (*(volatile uint8_t *)0xE000ED22)
#define SYSTICK_CTRL     (*(volatile uint32_t *)0xE000E010)
#define SYSTICK_LOAD     (*(volatile uint32_t *)0xE000E014)
#define SYSTICK_VAL      (*(volatile uint32_t *)0xE000E018)

#define SYSTICK_ENABLE    (1 << 0)
#define SYSTICK_TICKINT   (1 << 1)
#define SYSTICK_CLKSOURCE (1 << 2)


extern "C"
{

/// atm we don't need this function, however it will come handy in future iterations.
//  void printChar(char c)
//  {
//    *(volatile uint32_t *)0x4001100C |= (1 << 13) | (1 << 3);
//    *(volatile uint32_t *)0x40011004 = c;
//  }


  int main()
  {

    
    // wait for nothing :(
    while (1)
    {
      __asm__ volatile("wfi");
    }

    return 0;
  }
}
