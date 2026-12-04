.syntax unified
.thumb
.text
.global stubZS
stubZS:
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
    mov r3, r0
    cmp r3, #0
    blt skip
    mov r0, r3
    adr r1, msg
    ldr r2, lit_len
    movs r7, #4
    svc #0
    mov r0, r3
    movs r7, #6
    svc #0
skip:
    ldr.w r12, lit_slot
    ldr r0, [r12]
    ldr r1, [r12, #4]
    ldr r2, [r12, #8]
    ldr r3, [r12, #12]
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
lit_len:   .word 5
path: .asciz "/tmp/a6400_hook.log"
msg:  .ascii "hitA\n"
    .align 2
lit_ret: .word 0xBBBBBBBB
