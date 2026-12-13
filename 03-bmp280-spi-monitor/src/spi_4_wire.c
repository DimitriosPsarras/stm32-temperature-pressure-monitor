#include "spi_4_wire.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx.h"
#include <stdint.h>

void spi2_init(void){
	GPIO_InitTypeDef GPIO_InitStructure;
	
	// GPIOB clock enable
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	
	// SPI2 clock enable
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);    // SCK
	
	// GPIO Configuration

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15 ;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;						// AF because SPI peripheral controls these pins
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource14, GPIO_AF_SPI2);
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_SPI2);
	
	spi2_config();
	spi2_enable();
}

void spi2_config(void){
	
	/* Disable SPI before configuration */
	SPI2->CR1 &= ~SPI_CR1_SPE;

  SPI2->CR1 = 0;		// initialize all bits to zero

  SPI2->CR1 |= SPI_CR1_MSTR;   // master mode
  SPI2->CR1 |= SPI_CR1_SSM;    // software slave select
  SPI2->CR1 |= SPI_CR1_SSI;    // internal NSS high
	// MODE '11'
	SPI2->CR1 |= SPI_CR1_CPHA;
	SPI2->CR1 |= SPI_CR1_CPOL;

  /* BR[2:0] = 011 -> freq /16 */
  SPI2->CR1 |= (SPI_CR1_BR_1 | SPI_CR1_BR_0);

  /* No interrupts, no DMA, no hardware NSS output */
  SPI2->CR2 = 0;
}

void spi2_enable(void){
	/* Enable SPI */
  SPI2->CR1 |= SPI_CR1_SPE;
}

/* FULL DUPLEX SPI*/
uint8_t spi2_transfer(uint8_t data){
	/* transmit function */
	while(!(SPI2->SR & SPI_SR_TXE));
	
	*(volatile uint8_t*)&SPI2->DR = data;
	
	/* receive function */
	while(!(SPI2->SR & SPI_SR_RXNE));
	
	return *(volatile uint8_t*)&SPI2->DR;
}

void spi2_disable(void){
	/* Disable SPI */
	while(SPI2->SR & SPI_SR_BSY)
		;
  SPI2->CR1 &= ~SPI_CR1_SPE;
}
