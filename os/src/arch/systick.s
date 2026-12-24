.syntax unified
.cpu cortex-m4
.thumb

.extern rtos_check_timers
.extern wake_expired_tasks
.extern needs_context_switch @ bool needs_context_switch()

.global SysTick_Handler
.align 2
.thumb_func
.type SysTick_Handler, %function

SysTick_Handler:
  push {r3, lr}
  bl rtos_check_timers

  bl wake_expired_tasks

  bl needs_context_switch
  cbz r0, skip_context_switch

  @ set PendSV to pending to trigger a context switch
  ldr r0, =0xE000ED04         @ ICSR register address
  ldr r1, =(1 << 28)          @ PENDSVSET bit mask
  str r1, [r0]                @ Set PendSV to pending
  dsb                         @ ensure write completes before exception exit

  skip_context_switch:
  pop {r3, lr}
  bx lr