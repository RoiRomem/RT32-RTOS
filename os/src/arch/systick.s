.syntax unified
.cpu cortex-m4
.thumb

.global rtos_check_timers

.global SysTick_Handler
.align 2
.thumb_func
.type SysTick_Handler, %function

SysTick_Handler:
  push {lr}
  bl rtos_check_timers

  @ TODO: add conditional entry to this, because if we have 1 task we can save some cycles by not doing a context switch
  @ set PendSV to pending to trigger a context switch
  ldr r0, =0xE000ED04         @ ICSR register address
  ldr r1, =(1 << 28)          @ PENDSVSET bit mask
  str r1, [r0]                @ Set PendSV to pending
  dsb                         @ ensure write completes before exception exit
  bx lr