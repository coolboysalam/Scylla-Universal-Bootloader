.syntax unified
.cpu cortex-m7
.thumb
.section .isr_vector,"a",%progbits
.align 10
.word _estack
.word Reset_Handler
.word Default_Handler
.word HardFault_Handler
.rept 11
.word Default_Handler
.endr
.word SysTick_Handler
.rept 77
.word Default_Handler
.endr
.word OTG_HS_IRQHandler
.rept 72
.word Default_Handler
.endr
.weak HardFault_Handler
.thumb_set HardFault_Handler, Default_Handler
.weak SysTick_Handler
.thumb_set SysTick_Handler, Default_Handler
.weak OTG_HS_IRQHandler
.thumb_set OTG_HS_IRQHandler, Default_Handler
.section .text.Reset_Handler,"ax",%progbits
.global Reset_Handler
.thumb_func
Reset_Handler:
    cpsid i
    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata
1:  cmp r1, r2
    bhs 2f
    ldr r3, [r0], #4
    str r3, [r1], #4
    b 1b
2:  ldr r1, =_sbss
    ldr r2, =_ebss
    movs r3, #0
3:  cmp r1, r2
    bhs 4f
    str r3, [r1], #4
    b 3b
4:  bl scylla_boot_entry
    b Default_Handler
.thumb_func
Default_Handler:
    cpsid i
5:  wfi
    b 5b
