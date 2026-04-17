#ifndef ASM_SUPPORT_H
#define ASM_SUPPORT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

void asm_delay_cycles(uint32_t cycles);
uint32_t asm_wait_reg16_mask_set(volatile uint16_t *reg, uint16_t mask, uint32_t timeout);
uint32_t asm_wait_reg16_mask_clear(volatile uint16_t *reg, uint16_t mask, uint32_t timeout);
void *asm_memcpy_u8(void *dest, const void *src, uint32_t count);
void *asm_memset_u8(void *dest, uint8_t value, uint32_t count);

#ifdef __cplusplus
}
#endif

#endif