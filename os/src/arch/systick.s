.syntax unified
.cpu cortex-m4
.thumb

.global SysTick_Handler
.align 2
.thumb_func
.type SysTick_Handler, %function

SysTick_Handler:
  @ for now we only use Systick to trigger a context switch. however we will probably want to use it for other things in the future, so we will keep this handler here.

  @ set PendSV to pending to trigger a context switch
  ldr r0, =0xE000ED04         @ ICSR register address
  ldr r1, =(1 << 28)          @ PENDSVSET bit mask
  str r1, [r0]                @ Set PendSV to pending
  dsb                         @ ensure write completes before exception exit
  bx lr