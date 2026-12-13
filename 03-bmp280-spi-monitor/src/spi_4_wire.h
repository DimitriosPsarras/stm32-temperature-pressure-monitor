/*!
 * \file      spi_4_wire.h
 * \brief     Controller for hardware SPI module, configured
 *            as a master.
 */
#ifndef SPI_4_WIRE_H
#define SPI_4_WIRE_H

#include <stdint.h>
#include "stm32f4xx_gpio.h"

/*! \brief Initialises the hardware SPI module, any
 *         relevant pins and enables the module. Connection is 4-wire.
 */
void spi2_init(void);
void spi2_config(void);
void spi2_enable(void);
void spi2_disable(void);
uint8_t spi2_transfer(uint8_t data);

#endif