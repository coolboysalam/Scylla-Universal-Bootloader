.syntax unified
.cpu cortex-m7
.thumb
.section .text.scylla_app_handoff,"ax",%progbits
.global scylla_app_handoff
.type scylla_app_handoff,%function
.thumb_func
/* r0 = validated initial MSP, r1 = validated Thumb reset handler.
 * Only callable in privileged thread mode from clean reset, before
 * peripheral initialization. No C stack access after changing MSP.
 * Caller must establish verified image and reset-state preconditions. */
scylla_app_handoff:
    cpsid i
    ldr r2, =0xE000ED08
    ldr r3, =0x08020000
    str r3, [r2]
    dsb
    isb
    movs r2, #0
    msr control, r2
    isb
    msr basepri, r2
    msr faultmask, r2
    msr msp, r0
    cpsie i
    bx r1
.size scylla_app_handoff, .-scylla_app_handoff
