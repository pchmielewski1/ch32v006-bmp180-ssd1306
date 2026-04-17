# Notes

## Project Scope

This repository contains a focused CH32V006 firmware project for:
- SSD1306 128x32 over I2C1
- BMP180 over I2C1
- UART debug output on PD5

It is intentionally small and direct. The goal was to build a working, testable, easy-to-read embedded project rather than a large abstraction-heavy framework.

## Hardware Assumptions

- MCU clock is configured for 48 MHz using HSI -> PLL.
- I2C1 uses PC1 as SDA and PC2 as SCL.
- External pull-ups on SDA/SCL are expected.
- OLED target is SSD1306 128x32.
- BMP180 uses the standard 7-bit address `0x77`.
- UART debug is configured for 115200 baud on PD5.

## Design Notes

- The SSD1306 driver is specialized for 128x32 to keep the code smaller and simpler.
- The BMP180 driver implements the Bosch compensation algorithm directly instead of hiding it behind a generic framework.
- The I2C layer is shared and intentionally polling-based.
- The framebuffer is always flushed as a full 128x32 image.
- The current measurement loop is blocking.

## Practical Limitations

- This project is not intended to be a universal SSD1306 graphics framework.
- This project is not intended to be a complete sensor middleware layer.
- The serial monitor port is not hard-coded in `platformio.ini`; users may need to select the correct local port on their machine.
- WCH-Link should be in RV mode before upload/debug.

## If You Extend It

Good next extensions would be:
- partial OLED updates,
- a small bitmap/font layer,
- asynchronous BMP180 sampling,
- filtered pressure/temperature output,
- altitude or sea-level pressure calculations.

## Validation Status

This project was validated on real hardware:
- flash/upload works,
- UART boot log works,
- BMP180 reacts to temperature changes,
- SSD1306 displays measured temperature correctly.