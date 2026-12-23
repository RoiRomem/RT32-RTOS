.syntax unified
.cpu cortex-m4
.thumb

.global kernel_boot
.global Reset_Handler

.extern _sidata
.extern _sdata
.extern _edata
.extern _sbss
.extern _ebss
.extern _sstack
.extern _estack

/* reset Handler Code */
.section .text
.align 2
.thumb_func
.type Reset_Handler, %function

Reset_Handler:
  cpsid i               /* keep IRQs off until scheduler starts */
  ldr sp, =_estack      /* ensure MSP points to top of stack */

  ldr r0, =_sidata
  ldr r1, =_sdata
  ldr r2, =_edata

  copy_loop:
    cmp r1, r2
    bhs zero_bss_init
    ldr r3, [r0]
    add r0, #4
    str r3, [r1]
    add r1, #4
    b copy_loop

zero_bss_init:
  ldr r0, =_sbss
  ldr r1, =_ebss

  movs r2, #0
  zero_bss_loop:
    cmp r0, r1
    bhs stack_watermark_init
    str r2, [r0]
    add r0, #4
    b zero_bss_loop

stack_watermark_init:
  ldr r0, =_sstack
  mov r1, sp            /* stop at current SP so we don't overwrite active stack */
  ldr r2, =0xDEADBEEF

  watermark_loop:
    cmp r0, r1
    bhs run_main
    str r2, [r0]
    add r0, #4
    b watermark_loop

run_main:
  bl kernel_boot
hang:
  cpsid i               /* keep IRQs off if kernel ever returns */
  b hang                /* infinite loop so CPU doesn't fall into invalid memory */