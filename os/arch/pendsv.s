.syntax unified
.cpu cortex-m4
.thumb

.global PendSV_Handler
.align 2
.thumb_func
.type PendSV_Handler, %function
PendSV_Handler:
  bx lr
  @ for now this is unsused, im pretty sure this will be useful later on so im keeping this commented out
  /*cpsid i @ stop interruput
  mrs r0, psp @ put process stack pointer in r0 
  cbz r0, restore_context @ this jumps to restore context if we're in boot (psp not initialized)

  stmdb r0!, {r4-r11}        @ here we save the registered that aren't automatically saved on PendSV
  ldr r1, =current_tcb        @ store updated stack pointer back to current_tcb->sp
  ldr r1, [r1]
  str r0, [r1]
  

restore_context:
  push { r0, lr } @ save EXC_RETURN LR value (and r0 for 8-byte stack alignment) before C++ function call  
  bl get_next_tcb @ here we call use the C++ code to swap the currect task
  pop { r0, lr }

  @ now we need to load the current tcb into r0
  ldr r1, =current_tcb
  ldr r1, [r1]
  ldr r0, [r1]

  ldmia r0!, {r4-r11} @ restore the registered that aren't automatically saved
  msr psp, r0 @ put the new process stack pointer into psp
  
  cpsie i @ bring back interruputs 
  
  @ exit interruput mode 
  ldr lr, =0xFFFFFFFD
  bx lr */

