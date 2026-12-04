.syntax unified
.thumb
.text
.global stubHits
stubHits:
    push {r0, r1, r2, r3, r6, r7, r12, lr}
    ldr.w r12, lit_slot
    str r0, [r12]
    str r1, [r12, #4]
    str r2, [r12, #8]
    str r3, [r12, #12]
    adr r0, path
    ldr r1, lit_flags
    ldr r2, lit_mode
    movs r7, #5
    svc #0
    cmp r0, #0
    blt skip
    mov r3, r0
    mov r0, r3
    ldr.w r1, lit_slot
    movs r2, #16
    movs r7, #4
    svc #0
    mov r0, r3
    movs r7, #6
    svc #0
skip:
    pop {r0, r1, r2, r3, r6, r7, r12, lr}
    .balign 4
    .word 0x11111111
    .word 0x22222222
    .word 0x33333333
    ldr.w r12, lit_ret
    bx r12
    nop
    .align 2
lit_slot:  .word 0xAAAAAAAA
lit_flags: .word 0x441
lit_mode:  .word 0x1a4
lit_ret:   .word 0xBBBBBBBB
path: .asciz "/tmp/a6400_hits.bin"
