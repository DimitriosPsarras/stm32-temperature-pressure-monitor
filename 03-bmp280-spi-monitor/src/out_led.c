#include "out_led.h"
#include "platform.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_gpio.h"
#include "gpio.h"

void out_led_init(){
	
	GPIO_InitTypeDef GPIO_OutLed;
	
	/* GPIOC clock enable */
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	
	GPIO_OutLed.GPIO_Pin = GPIO_Pin_5;
	GPIO_OutLed.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_OutLed.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_OutLed.GPIO_OType = GPIO_OType_PP;
	GPIO_OutLed.GPIO_PuPd = GPIO_PuPd_NOPULL;
	
	GPIO_Init(GPIOC, &GPIO_OutLed);
	
	gpio_set(PC_5, 0);
}

void my_led(void){
	gpio_toggle(PC_5);
}

void out_led_on(){
	gpio_set(PC_5, 1);
}

void out_led_off(){
	gpio_set(PC_5, 0);
}