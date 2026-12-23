.syntax unified
.cpu cortex-m4
.thumb

.extern current_tcb
.extern get_next_tcb

.global PendSV_Handler
.align 2
.thumb_func
.type PendSV_Handler, %function
PendSV_Handler:
  cpsid i
  ldr r1, =current_tcb
  ldr r1, [r1]                @ r1 = outgoing TCB*
  cbz r1, restore_context     @ skip saving if no outgoing task (initial boot)

  mrs r0, psp
  cbz r0, restore_context     @ safety guard if PSP is 0

  stmdb r0!, {r4-r11}         @ save outgoing R4-R11 on outgoing task's PSP stack
  str r0, [r1, #0]            @ save updated SP into outgoing TCB

restore_context:
  push {r3, lr}               @ keep MSP 8-byte aligned across C++ call
  bl get_next_tcb             @ updates current_tcb to next ready task
  pop {r3, lr}

  ldr r1, =current_tcb
  ldr r1, [r1]                @ r1 = incoming TCB*
  cbz r1, halt_system         @ trap if scheduler wasn't initialized

  ldr r0, [r1, #0]            @ r0 = incoming task's saved SP

/*
temp code for checking if psp is aligned feel free to
remove once verified
*/
  tst r0, #7
  bne halt_system
@ end of temp code

  ldmia r0!, {r4-r11}         @ restore incoming R4-R11
  msr psp, r0                 @ update PSP to incoming task's stack

  ldr lr, =0xFFFFFFFD         @ return to Thread mode using PSP
  cpsie i
  bx lr

halt_system:
  bkpt #0                     @ stops execution if debugger is attached
  b halt_system

/*
shouldnt be used to jump directly to arbitrary C functions with multiple arguments.
*/
.global rtos_launch_first_task
.align 2
.thumb_func
.type rtos_launch_first_task, %function
rtos_launch_first_task:
  msr psp, r0
  movs r1, #2                 @ CONTROL.SPSEL = 1 (Thread mode uses PSP)
  msr control, r1
  isb

  pop {r4-r11}                @ software frame (8 words)
  ldr r12, [sp, #16]          @ R12
  ldr lr,  [sp, #20]          @ LR
  ldr r1,  [sp, #24]          @ PC (task_trampoline)
  orr r1, r1, #1              @ ensure Thumb bit is set for bx
  ldr r0,  [sp, #0]           @ R0 (Task* argument)
  add sp,  sp, #32            @ discard 8-word HW frame (R0..R3, R12, LR, PC, xPSR)
  cpsie i
  bx r1