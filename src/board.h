#ifndef BOARD_H
#define BOARD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <ch32v00X.h>

void board_led_init(void);
void board_led_toggle(void);
void board_led_set(uint8_t on);

#ifdef __cplusplus
}
#endif

#endif
