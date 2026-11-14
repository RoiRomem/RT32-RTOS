.syntax unified
.cpu cortex-m4
.thumb

.extern PendSV_Handler
.extern SysTick_Handler

.global DefaultHandler

.global vector_table
.section .isr_vector, "a", %progbits
.align 2
vector_table:
    .word _estack          /* initial Stack Pointer (from linker.ld) */
    .word Reset_Handler    /* reset Vector (Entry Point PC) */
    .word DefaultHandler   @ 2: NMI
    .word HardFault_Handler @ 3: HardFault
    .word DefaultHandler   @ 4: MemManage
    .word DefaultHandler   @ 5: BusFault
    .word DefaultHandler   @ 6: UsageFault
    .word 0, 0, 0, 0       @ 7-10: Reserved
    .word DefaultHandler   @ 11: SVCall
    .word DefaultHandler   @ 12: DebugMon
    .word DefaultHandler   @ 13: Reserved
    .word PendSV_Handler   @ 14: PendSV Handler 
    .word SysTick_Handler  @ 15: SysTick 


.align 2
.thumb_func
.type DefaultHandler, %function
DefaultHandler:
    mrs r0, IPSR
    bkpt #0
    b .

.align 2
.thumb_func
.type HardFault_Handler, %function
HardFault_Handler:
    tst lr, #4
    ite eq
    mrseq r0, msp
    mrsne r0, psp

    ldr r1, =_estack
    msr msp, r1

    bl hardfault_print_c 

    bkpt #0
    b .
