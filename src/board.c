#include "board.h"

void board_led_init(void)
{
    GPIO_InitTypeDef gpio_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);

    gpio_init.GPIO_Pin = GPIO_Pin_4;
    gpio_init.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio_init.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOC, &gpio_init);
}

void board_led_toggle(void)
{
    if (GPIO_ReadOutputDataBit(GPIOC, GPIO_Pin_4) == Bit_SET) {
        GPIO_ResetBits(GPIOC, GPIO_Pin_4);
    } else {
        GPIO_SetBits(GPIOC, GPIO_Pin_4);
    }
}

void board_led_set(uint8_t on)
{
    if (on != 0U) {
        GPIO_SetBits(GPIOC, GPIO_Pin_4);
    } else {
        GPIO_ResetBits(GPIOC, GPIO_Pin_4);
    }
}
