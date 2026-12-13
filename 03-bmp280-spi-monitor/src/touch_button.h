/*!
 * \file      touch_button.h
 * \brief     Touch button interrupt header file.
 */

#ifndef TOUCH_BUTTON_H
#define TOUCH_BUTTON_H

#include "platform.h"
#include "gpio.h"

// init 
void touch_init(void);
// callback
void gpio_set_callback_2(void(*callback)(int status));
// enable
void touch_enable(void);
// disable
void touch_disable(void);
// trigger
void gpio_set_trigger_2(TriggerMode trig);


extern volatile uint32_t exti2_count;

#endif