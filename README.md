# STM32 Embedded Systems Labs

Three independent Keil µVision projects for the **NUCLEO-F411RE** (STM32F411RE), developed for the Microprocessors and Peripherals course. The labs cover ARM assembly called from C, interrupt-driven UART firmware, and a BMP280 environmental monitor with a custom register-level SPI driver.

## 03 · BMP280 environmental monitor

[Keil project](03-bmp280-spi-monitor/src/lab3.uvprojx) · [Lab report (Greek PDF)](03-bmp280-spi-monitor/docs/report_03.pdf)

The application reads air pressure and temperature from a Bosch BMP280, calculates relative altitude from a reference pressure, and reports measurements and status over UART. Timer, UART, and GPIO interrupts signal events for the main loop. A capacitive touch input switches between active and eco modes, and an external LED indicates alerts.

- **Custom four-wire SPI driver.** [`spi_4_wire.c`](03-bmp280-spi-monitor/src/spi_4_wire.c) configures the STM32's SPI2 peripheral as a master in mode 3, with a clock prescaler of 16. The transfer routine polls the transmit and receive status flags and exchanges bytes through the SPI data register.
- **BMP280 SPI transactions.** [`bpm280.c`](03-bmp280-spi-monitor/src/bpm280.c) controls chip select in software, implements the sensor's read/write address framing, and reads all six pressure and temperature bytes in a single burst. It reads the factory calibration coefficients and applies the datasheet's compensation formulas to the raw ADC readings.
- **Application logic.** [`main.c`](03-bmp280-spi-monitor/src/main.c) coordinates measurement scheduling, sensor settings, UART commands, and alerts. [`touch_button.c`](03-bmp280-spi-monitor/src/touch_button.c) provides a separate GPIO interrupt callback for the touch input.

### Firmware bring-up

On startup, the firmware reads the BMP280 chip ID over SPI and prints it over UART. The application proceeds only if the ID is **`0x58`**. During operation, UART reports temperature, pressure, and relative altitude. The timer schedules reports every **1 s in active mode** and **5 s in eco mode**.

| Signal | STM32 pin |
| --- | --- |
| SPI2 SCK | PB13 |
| SPI2 MISO | PB14 |
| SPI2 MOSI | PB15 |
| BMP280 chip select | PA8 |

The [Lab 03 report](03-bmp280-spi-monitor/docs/report_03.pdf) documents the team's sensor interface and firmware design. The pin mapping and startup check above come from the firmware.

### Hardware references

| Reference | Where it informed the implementation |
| --- | --- |
| STMicroelectronics **RM0383**, STM32F411xC/E reference manual, Rev. 4 | RCC clock setup, GPIO alternate functions, SPI2 control and status registers, and EXTI configuration. |
| Bosch Sensortec **BMP280 Datasheet**, BST-BMP280-DS001, Rev. 1.26 | Choice of four-wire SPI, byte framing and burst reads, register map, oversampling and filter settings, and pressure/temperature compensation. |
| Seeed Studio **Grove – Touch Sensor User Manual** and **HLMP-S-series LED datasheet** | Supporting references for the touch input and external LED hardware. |

## 02 · UART and interrupts

[Keil project](02-uart-and-interrupts/src/lab2.uvprojx) · [Lab report (Greek PDF)](02-uart-and-interrupts/docs/report_02.pdf)

An interrupt-driven C application accepts a digit profile over UART at **115200 baud** and uses it to vary the warning LED's blink rate. The firmware uses receive callbacks, a timer, and a button interrupt to handle UART input, timeouts, an emergency-stop state, and an unlock sequence.

## 01 · ARM assembly and C

[Keil project](01-arm-assembly-and-c/src/lab1.uvprojx) · [Lab report (Greek PDF)](01-arm-assembly-and-c/docs/report_01.pdf)

A C harness calls ARM assembly routines for a character-based hash, an XOR checksum, a clearance-level calculation, and the recursive Lucas sequence. The exercise demonstrates argument passing, register preservation, stack use, and recursion across the C/assembly boundary.

## Open in Keil µVision

Install Keil::STM32F4xx_DFP@2.17.0 and resolve the declared components in Keil µVision under Manage Run-Time Environment, including Device → Startup. Labs 02 and 03 also require the original course-supplied driver bundle. If you have access to it, place it in the corresponding lab’s src/drivers/ directory before building.

Open the `.uvprojx` for one lab at a time. The projects are configured for **Arm Compiler 6.24** and **STM32F4xx_DFP 2.17.0**, with CMSIS components declared in the project files. Lab 01 also declares CMSIS-Compiler components for ITM-based I/O.

## Authors

**Katerina Almpani** and **Dimitrios Psarras** · Microprocessors and Peripherals, May 2026
