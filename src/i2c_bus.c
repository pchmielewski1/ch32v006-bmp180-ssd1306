#include "i2c_bus.h"

#include <stddef.h>

#include <ch32v00X.h>

#include "asm_support.h"

#define I2C_STAR1_MASK_SB      0x0001U
#define I2C_STAR1_MASK_ADDR    0x0002U
#define I2C_STAR1_MASK_BTF     0x0004U
#define I2C_STAR1_MASK_RXNE    0x0040U
#define I2C_STAR1_MASK_TXE     0x0080U
#define I2C_STAR1_MASK_BERR    0x0100U
#define I2C_STAR1_MASK_ARLO    0x0200U
#define I2C_STAR1_MASK_AF      0x0400U
#define I2C_STAR1_MASK_OVR     0x0800U
#define I2C_STAR2_MASK_BUSY    0x0002U
#define I2C_ERROR_MASK         (I2C_STAR1_MASK_BERR | I2C_STAR1_MASK_ARLO | I2C_STAR1_MASK_AF | I2C_STAR1_MASK_OVR)

static i2c_bus_config_t g_i2c_config = {100000U, 480000U};

static void i2c_clear_addr(void)
{
    volatile uint16_t clear_sequence;

    clear_sequence = I2C1->STAR1;
    clear_sequence = I2C1->STAR2;
    (void)clear_sequence;
}

static void i2c_clear_error_flags(void)
{
    I2C1->STAR1 &= (uint16_t)~I2C_ERROR_MASK;
}

static i2c_bus_status_t i2c_status_from_star1(uint16_t star1)
{
    if ((star1 & I2C_STAR1_MASK_AF) != 0U) {
        return I2C_BUS_ERR_NACK;
    }

    if ((star1 & I2C_STAR1_MASK_BERR) != 0U) {
        return I2C_BUS_ERR_BERR;
    }

    if ((star1 & I2C_STAR1_MASK_ARLO) != 0U) {
        return I2C_BUS_ERR_ARLO;
    }

    if ((star1 & I2C_STAR1_MASK_OVR) != 0U) {
        return I2C_BUS_ERR_OVR;
    }

    return I2C_BUS_ERR_TIMEOUT;
}

static void i2c_apply_config(void)
{
    GPIO_InitTypeDef gpio_init = {0};
    I2C_InitTypeDef i2c_init = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC | RCC_PB2Periph_AFIO, ENABLE);
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_I2C1, ENABLE);

    RCC_PB1PeriphResetCmd(RCC_PB1Periph_I2C1, ENABLE);
    RCC_PB1PeriphResetCmd(RCC_PB1Periph_I2C1, DISABLE);

    gpio_init.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    gpio_init.GPIO_Mode = GPIO_Mode_AF_OD;
    gpio_init.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOC, &gpio_init);

    I2C_StructInit(&i2c_init);
    i2c_init.I2C_ClockSpeed = g_i2c_config.clock_hz;
    i2c_init.I2C_Mode = I2C_Mode_I2C;
    i2c_init.I2C_DutyCycle = I2C_DutyCycle_2;
    i2c_init.I2C_OwnAddress1 = 0x00U;
    i2c_init.I2C_Ack = I2C_Ack_Enable;
    i2c_init.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;

    I2C_Init(I2C1, &i2c_init);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    I2C_Cmd(I2C1, ENABLE);
    i2c_clear_error_flags();
}

static void i2c_abort_transaction(uint8_t reset_bus)
{
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    i2c_clear_error_flags();

    if (reset_bus != 0U) {
        i2c_bus_reset();
    }
}

static i2c_bus_status_t i2c_wait_idle(void)
{
    if (asm_wait_reg16_mask_clear(&I2C1->STAR2, I2C_STAR2_MASK_BUSY, g_i2c_config.timeout_cycles) == 0U) {
        return I2C_BUS_ERR_BUSY;
    }

    return I2C_BUS_OK;
}

static i2c_bus_status_t i2c_wait_star1(uint16_t desired_mask)
{
    uint16_t star1;

    if (asm_wait_reg16_mask_set(&I2C1->STAR1, (uint16_t)(desired_mask | I2C_ERROR_MASK), g_i2c_config.timeout_cycles) == 0U) {
        return I2C_BUS_ERR_TIMEOUT;
    }

    star1 = I2C1->STAR1;

    if ((star1 & I2C_ERROR_MASK) != 0U) {
        return i2c_status_from_star1(star1);
    }

    return I2C_BUS_OK;
}

static i2c_bus_status_t i2c_generate_start(void)
{
    I2C_GenerateSTART(I2C1, ENABLE);
    return i2c_wait_star1(I2C_STAR1_MASK_SB);
}

static i2c_bus_status_t i2c_send_address(uint8_t address7, uint8_t direction)
{
    I2C_Send7bitAddress(I2C1, (uint8_t)(address7 << 1), direction);
    return i2c_wait_star1(I2C_STAR1_MASK_ADDR);
}

static i2c_bus_status_t i2c_send_data_and_wait(uint8_t value)
{
    I2C_SendData(I2C1, value);
    return i2c_wait_star1(I2C_STAR1_MASK_TXE);
}

static i2c_bus_status_t i2c_write_sequence(uint8_t address7,
                                           const uint8_t *head,
                                           uint16_t head_length,
                                           const uint8_t *tail,
                                           uint16_t tail_length)
{
    uint16_t index;
    i2c_bus_status_t status;

    if ((head_length == 0U) && (tail_length == 0U)) {
        return I2C_BUS_ERR_PARAM;
    }

    if (((head_length != 0U) && (head == NULL)) || ((tail_length != 0U) && (tail == NULL))) {
        return I2C_BUS_ERR_PARAM;
    }

    status = i2c_wait_idle();
    if (status != I2C_BUS_OK) {
        i2c_bus_reset();
        return status;
    }

    i2c_clear_error_flags();

    status = i2c_generate_start();
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    status = i2c_send_address(address7, I2C_Direction_Transmitter);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction((uint8_t)(status != I2C_BUS_ERR_NACK));
        return status;
    }

    i2c_clear_addr();

    for (index = 0U; index < head_length; ++index) {
        status = i2c_send_data_and_wait(head[index]);
        if (status != I2C_BUS_OK) {
            i2c_abort_transaction(1U);
            return status;
        }
    }

    for (index = 0U; index < tail_length; ++index) {
        status = i2c_send_data_and_wait(tail[index]);
        if (status != I2C_BUS_OK) {
            i2c_abort_transaction(1U);
            return status;
        }
    }

    status = i2c_wait_star1(I2C_STAR1_MASK_BTF);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    I2C_GenerateSTOP(I2C1, ENABLE);
    return I2C_BUS_OK;
}

void i2c_bus_init(const i2c_bus_config_t *config)
{
    if (config != NULL) {
        if (config->clock_hz != 0U) {
            g_i2c_config.clock_hz = config->clock_hz;
        }

        if (config->timeout_cycles != 0U) {
            g_i2c_config.timeout_cycles = config->timeout_cycles;
        }
    }

    i2c_apply_config();
}

void i2c_bus_reset(void)
{
    i2c_apply_config();
}

i2c_bus_status_t i2c_bus_probe(uint8_t address7)
{
    i2c_bus_status_t status;

    status = i2c_wait_idle();
    if (status != I2C_BUS_OK) {
        i2c_bus_reset();
        return status;
    }

    i2c_clear_error_flags();

    status = i2c_generate_start();
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    status = i2c_send_address(address7, I2C_Direction_Transmitter);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction((uint8_t)(status != I2C_BUS_ERR_NACK));
        return status;
    }

    i2c_clear_addr();
    I2C_GenerateSTOP(I2C1, ENABLE);
    return I2C_BUS_OK;
}

i2c_bus_status_t i2c_bus_write_prefixed(uint8_t address7, uint8_t prefix, const uint8_t *data, uint16_t length)
{
    return i2c_write_sequence(address7, &prefix, 1U, data, length);
}

i2c_bus_status_t i2c_bus_write_register(uint8_t address7, uint8_t reg, uint8_t value)
{
    const uint8_t head[2] = {reg, value};

    return i2c_write_sequence(address7, head, 2U, NULL, 0U);
}

i2c_bus_status_t i2c_bus_read_u8(uint8_t address7, uint8_t reg, uint8_t *value)
{
    i2c_bus_status_t status;

    if (value == NULL) {
        return I2C_BUS_ERR_PARAM;
    }

    status = i2c_wait_idle();
    if (status != I2C_BUS_OK) {
        i2c_bus_reset();
        return status;
    }

    i2c_clear_error_flags();
    I2C_AcknowledgeConfig(I2C1, ENABLE);

    status = i2c_generate_start();
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    status = i2c_send_address(address7, I2C_Direction_Transmitter);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction((uint8_t)(status != I2C_BUS_ERR_NACK));
        return status;
    }

    i2c_clear_addr();

    status = i2c_send_data_and_wait(reg);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    status = i2c_wait_star1(I2C_STAR1_MASK_BTF);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    status = i2c_generate_start();
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    I2C_AcknowledgeConfig(I2C1, DISABLE);

    status = i2c_send_address(address7, I2C_Direction_Receiver);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction((uint8_t)(status != I2C_BUS_ERR_NACK));
        return status;
    }

    i2c_clear_addr();
    I2C_GenerateSTOP(I2C1, ENABLE);

    status = i2c_wait_star1(I2C_STAR1_MASK_RXNE);
    if (status != I2C_BUS_OK) {
        i2c_abort_transaction(1U);
        return status;
    }

    *value = I2C_ReceiveData(I2C1);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return I2C_BUS_OK;
}

i2c_bus_status_t i2c_bus_read_bytes_incrementing(uint8_t address7, uint8_t start_reg, uint8_t *data, uint16_t length)
{
    uint16_t index;
    i2c_bus_status_t status;

    if ((data == NULL) || (length == 0U)) {
        return I2C_BUS_ERR_PARAM;
    }

    for (index = 0U; index < length; ++index) {
        status = i2c_bus_read_u8(address7, (uint8_t)(start_reg + index), &data[index]);
        if (status != I2C_BUS_OK) {
            return status;
        }
    }

    return I2C_BUS_OK;
}