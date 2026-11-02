#include "../util/debug.h"

extern "C"
{

  int main()
  {
    printf("Hello, world!\n");
    
    // wait for nothing :(
    while (1)
    {
      __asm__ volatile("wfi");
    }

    return 0;
  }
}
