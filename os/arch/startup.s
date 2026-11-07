.syntax unified
.cpu cortex-m4
.thumb

.global kernel_boot

.global Reset_Handler

/* reset Handler Code */
.section .text
.align 2
.thumb_func
.type Reset_Handler, %function

Reset_Handler:
  ldr r0, =_sidata
  ldr r1, =_sdata
  ldr r2, =_edata

  copy_loop:
    cmp r1, r2
    bge zero_bss_init
    ldr r3, [r0] /* load into r3, contentss of r0 aka flash mem */
    add r0, #4 /* advances addr by 4 (next word) */
    str r3, [r1] /* stores contents to r1 */
    add r1, #4 
    b copy_loop

zero_bss_init:
  ldr r0, = _sbss
  ldr r1, = _ebss

  movs r2, #0
  zero_bss_loop:
    cmp r0, r1
    bge run_main
    str r2, [r0]
    add r0, #4
    b zero_bss_loop

run_main:
  bl kernel_boot
hang:
  b hang               /* infinite loop so CPU doesn't fall into invalid memory */
