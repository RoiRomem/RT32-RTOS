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
  push {r0, lr}               @ maintain 8-byte stack alignment across C++ call
  bl get_next_tcb             @ updates current_tcb to next ready task
  pop {r0, lr}

  ldr r1, =current_tcb
  ldr r1, [r1]                @ r1 = incoming TCB*
  cbz r1, scheduler_halt      @ trap if scheduler wasn't initialized

  ldr r0, [r1, #0]            @ r0 = incoming task's saved SP
  ldmia r0!, {r4-r11}         @ restore incoming R4-R11
  msr psp, r0                 @ update PSP to incoming task's stack

  ldr lr, =0xFFFFFFFD         @ return to Thread mode using PSP
  cpsie i                     @ re-enable interrupts before exiting handler
  bx lr

scheduler_halt:
  bkpt #0
  b scheduler_halt