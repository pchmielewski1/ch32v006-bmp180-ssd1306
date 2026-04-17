# CH32V006 + SSD1306 + BMP180

![CH32V006 with SSD1306 OLED and BMP180 sensor](img/main.jpg)

Small PlatformIO firmware for the WeAct CH32V006F8U6 board.
It reads temperature and pressure from a BMP180 over I2C, prints debug data over UART, and shows the temperature on a 128x32 SSD1306 OLED.

Tested on hardware with:
- working BMP180 measurements,
- correct OLED output,
- working UART boot log,
- working upload through WCH-Link-E.

## Hardware

- MCU: CH32V006F8U6
- Board: WeAct Studio CH32V0 3.3V Core Board
- Programmer/debugger: WCH-Link-E
- Display: SSD1306 128x32 over I2C
- Sensor: BMP180 over I2C
- Status LED: PC4
- Debug UART: USART1 TX on PD5 at 115200 bps

## Wiring

- PC1 = I2C1 SDA
- PC2 = I2C1 SCL
- PD5 = UART TX
- PC4 = LED
- BMP180 I2C address = 0x77
- SSD1306 I2C address = 0x3C

The tested setup used external 10 kOhm pull-ups on SDA and SCL.

## Project Layout

- [platformio.ini](platformio.ini): PlatformIO configuration
- [src/main.c](src/main.c): application entry point
- [src/i2c_bus.c](src/i2c_bus.c) and [src/i2c_bus.h](src/i2c_bus.h): shared I2C layer
- [src/ssd1306.c](src/ssd1306.c) and [src/ssd1306.h](src/ssd1306.h): SSD1306 driver and drawing code
- [src/bmp180.c](src/bmp180.c) and [src/bmp180.h](src/bmp180.h): BMP180 driver and compensation math
- [src/board.c](src/board.c) and [src/board.h](src/board.h): board helpers
- [src/blink_asm.S](src/blink_asm.S) and [src/asm_support.h](src/asm_support.h): small assembly helpers

## How It Is Split

The code has three main parts:

1. A polling I2C transport layer built on the MCU I2C1 peripheral
2. An SSD1306 library for 128x32 panels
3. A BMP180 library with the Bosch compensation algorithm

[src/main.c](src/main.c) only ties them together:
- sets the 48 MHz clock,
- starts the debug UART,
- initializes I2C1,
- initializes the SSD1306 and BMP180,
- reads temperature and pressure,
- prints the results,
- updates the OLED.

## Component Summary

### SSD1306

- 128x32 framebuffer in RAM
- pixel and filled-rectangle drawing
- large centered temperature rendering
- full framebuffer flush over I2C
- scroll commands and basic display control

Notes:
- written for SSD1306 128x32, not as a generic graphics library
- no font engine
- no partial refresh
- framebuffer uses 512 bytes of RAM

### BMP180

- chip ID check
- calibration coefficient readout
- oversampling support from OSS 0 to 3
- uncompensated UT and UP reads
- full datasheet compensation
- temperature output in tenths of a degree Celsius
- pressure output in pascals

Notes:
- measurement loop is blocking
- no filtering yet
- no altitude or sea-level pressure calculation
- no asynchronous sampling state machine

### I2C1 Layer

- polling master mode
- timeouts on critical bus states
- basic error reporting
- probe, register write, single-byte read, incrementing reads

Notes:
- no DMA
- no interrupt-driven transfers
- no stuck-bus recovery by manual SCL clocking
- multi-byte reads are simple incrementing register reads

## Memory Footprint

Final linked image:

- total flash used: 12228 bytes
- static RAM used: 752 bytes
- total SRAM reservation reported by PlatformIO: 1264 bytes
- reserved linker stack inside that number: 512 bytes

Module sizes:

- SSD1306: 1129 bytes flash, 513 bytes RAM
- BMP180: 832 bytes flash, 26 bytes RAM
- shared I2C: 1070 bytes flash, 8 bytes RAM
- main: 1010 bytes flash, 0 bytes RAM
- board: 90 bytes flash, 0 bytes RAM
- ASM helpers: 102 bytes flash, 0 bytes RAM

## Example Boot Log

```text
SystemClk:48000000
ChipID:00620620
ClockPath:HSI->PLL 48MHz
DebugUART:USART1 TX=PD5 115200
I2C1:PC1/PC2 pull-up 10k
OLED:SSD1306 128x32
BARO:BMP180
ProbeSSD1306:0
ProbeBMP180:0
InitSSD1306:0
InitBMP180:0
BMP180ID:55 OSS:0
UT:27422 UP:42120 T:25.3C P:100685Pa
```

## Build

If `pio` is in your shell path:

```sh
pio run
```

If you use the local PlatformIO environment used during validation:

```sh
/home/user/.platformio/penv/bin/pio run
```

## Upload

```sh
pio run -t upload
```

## UART Monitor

```sh
pio device monitor -b 115200
```

If you need to choose the port manually:

```sh
pio device list
pio device monitor -b 115200 -p /dev/ttyACM0
```

## Notes

- WCH-Link-E should be switched to RV mode.
- [platformio.ini](platformio.ini) is intentionally portable and does not hard-code `monitor_port`.