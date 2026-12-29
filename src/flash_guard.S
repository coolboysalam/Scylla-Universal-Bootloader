.syntax unified
.cpu cortex-m7
.thumb
.section .text.scylla_guard_load,"ax",%progbits
.global scylla_guard_load
.global scylla_guard_fault_pc
.global scylla_guard_fail_pc
.thumb_func
scylla_guard_load:
scylla_guard_fault_pc:
    ldr r2, [r0]
    str r2, [r1]
    movs r0, #1
    bx lr
scylla_guard_fail_pc:
    movs r0, #0
    bx lr

.section .text.HardFault_Handler,"ax",%progbits
.global HardFault_Handler
.thumb_func
HardFault_Handler:
    /* Only basic MSP thread exception frames are eligible. */
    ldr r2, =0xfffffff9
    cmp lr, r2
    bne 1f
    mrs r0, msp
    b scylla_guard_hardfault
1:  cpsid i
2:  wfi
    b 2b
