.syntax unified
.cpu cortex-m4
.thumb

@ void saveContext(TCB* current)
@ R0 pointer to outgoing tcb
.global saveContext
.type saveContext, %function
saveContext:
    @ this assumes PENDSV is called beforehand
    mrs r1, psp @ move outgoing tasks's psp into r1 temporarly
    stmdb r1!, {r4-r11} @ store r4-r11 onto the stack
    str r1 [r0, #0] store the outgoing psp into the outgoing task's tcb
    bx lr