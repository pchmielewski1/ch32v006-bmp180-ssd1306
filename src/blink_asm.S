    .section .text.asm_delay_cycles,"ax",@progbits
    .align 2
    .global asm_delay_cycles
    .type asm_delay_cycles, @function

    .section .text.asm_wait_reg16_mask_set,"ax",@progbits
    .align 2
    .global asm_wait_reg16_mask_set
    .type asm_wait_reg16_mask_set, @function

    .section .text.asm_wait_reg16_mask_clear,"ax",@progbits
    .align 2
    .global asm_wait_reg16_mask_clear
    .type asm_wait_reg16_mask_clear, @function

    .section .text.asm_memcpy_u8,"ax",@progbits
    .align 2
    .global asm_memcpy_u8
    .type asm_memcpy_u8, @function

    .section .text.asm_memset_u8,"ax",@progbits
    .align 2
    .global asm_memset_u8
    .type asm_memset_u8, @function

asm_delay_cycles:
    beqz a0, .Ldone

.Lloop:
    addi a0, a0, -1
    nop
    bnez a0, .Lloop

.Ldone:
    ret

asm_wait_reg16_mask_set:
    beqz a2, .Lwait_set_timeout

.Lwait_set_loop:
    lhu t0, 0(a0)
    and t0, t0, a1
    bnez t0, .Lwait_set_success
    addi a2, a2, -1
    bnez a2, .Lwait_set_loop

.Lwait_set_timeout:
    li a0, 0
    ret

.Lwait_set_success:
    li a0, 1
    ret

asm_wait_reg16_mask_clear:
    beqz a2, .Lwait_clear_timeout

.Lwait_clear_loop:
    lhu t0, 0(a0)
    and t0, t0, a1
    beqz t0, .Lwait_clear_success
    addi a2, a2, -1
    bnez a2, .Lwait_clear_loop

.Lwait_clear_timeout:
    li a0, 0
    ret

.Lwait_clear_success:
    li a0, 1
    ret

asm_memcpy_u8:
    mv t0, a0
    beqz a2, .Lmemcpy_done

.Lmemcpy_loop:
    lbu t1, 0(a1)
    sb t1, 0(a0)
    addi a0, a0, 1
    addi a1, a1, 1
    addi a2, a2, -1
    bnez a2, .Lmemcpy_loop

.Lmemcpy_done:
    mv a0, t0
    ret

asm_memset_u8:
    mv t0, a0
    beqz a2, .Lmemset_done

.Lmemset_loop:
    sb a1, 0(a0)
    addi a0, a0, 1
    addi a2, a2, -1
    bnez a2, .Lmemset_loop

.Lmemset_done:
    mv a0, t0
    ret
