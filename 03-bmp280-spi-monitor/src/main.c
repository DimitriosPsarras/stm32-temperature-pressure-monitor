// P0 = 1013.25 
// flags to allazoyn me user button
// to output tou T apo thn synarthsh gia na to paroume sthoy pragmatikoys
// bathmous thelei /100

// ta pascal gia na ta paroyme se Pa --> /256 k se hPa -->/25600

// panta prin apo thn klhsh ths synarthshs pieshs na kalesoyme thn synarthsh ths temp

#include "bmp280.h"
#include "spi_4_wire.h"
#include "gpio.h"
#include "timer.h"
#include "platform.h"
#include "leds.h"
#include "uart.h"
#include "out_led.h"
#include "touch_button.h"
#include "stm32f4xx.h"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#define BAUD 115200
#define BUFFER_SIZE 10


// FLAGS

volatile uint32_t system_ms = 0;

volatile bool touch_button_pressed = false;
volatile bool active_mode_on = true;				// true because start with active mode idle

volatile bool active_mode_print = false;
volatile bool eco_mode_print = false;
volatile bool blinking = false;
volatile bool print_alert = false;

volatile bool led_state = false;

volatile bool buffer_full = false;

volatile bool button_pressed = false;
volatile bool emergency = false;

volatile bool emergency_check = false;
volatile bool press_deriv_available = false;

volatile bool f_pressed = false;
volatile bool c_pressed = false;
volatile bool s_pressed = false;
volatile bool invalid_character = false;

volatile bool filter_state = true;

// GLOBAL VARIABLES
volatile uint32_t timer_active_counter = 0;
volatile uint32_t timer_eco_counter = 0;
volatile uint32_t timer_led_counter = 0;
volatile uint32_t timer_check_counter = 0;
volatile uint32_t timer_deriv_counter = 0;
volatile uint32_t timer_emergency_counter = 0;

static float p0_hpa = 1013.25; // initial value

volatile float current_temp;
volatile float current_press;

volatile float press_10s;
volatile float press_0s;

bmp280_measurement results;

// BUFFERS
volatile float pressure_buffer[BUFFER_SIZE];
volatile uint32_t buffer_index = 0;

volatile float pressure_buffer_10s[BUFFER_SIZE];
volatile uint32_t buffer_10s_index = 0;

uint8_t mode = NORMAL_MODE;
uint8_t filter = FILTER_ON;


typedef enum{
	active_mode,
	eco_mode
}sys_state;

sys_state current_state = active_mode ;
sys_state temp_state;
sys_state previous_state = eco_mode;

void touch_isr(int status){
	(void) status;
	//------------------------------------------------------------------------------------
	 static uint32_t last_touch_ms = 0;
   uint32_t now = system_ms;

  if((now - last_touch_ms) < 200){
      return;
  }

  last_touch_ms = now;
	//------------------------------------------------------------------------------------
	touch_button_pressed = true;
	
	active_mode_on =! active_mode_on; // timer flag
	
	// SWAP STATES
	temp_state = current_state;
	current_state = previous_state;
	previous_state = temp_state;
}

void timer_isr(){
	
	
	system_ms++;
	
	if(emergency){
		timer_emergency_counter++;
		if(timer_emergency_counter>=500){
			timer_emergency_counter = 0;
			print_alert = true;
		}
		return;
	}
	
	if(active_mode_on){
		timer_active_counter++;
		timer_led_counter++;
		if(timer_active_counter>=1000){
			active_mode_print = true;
			timer_active_counter = 0;
		}
		if(timer_led_counter>=125){
			blinking = true;
			timer_led_counter = 0;
		}
	}
	
	else{
		timer_eco_counter++;
		timer_led_counter++;
		if(timer_eco_counter>=5000){
			eco_mode_print = true;
			timer_eco_counter = 0;
		}
		if(timer_led_counter>=1000){
			blinking = true;
			timer_led_counter = 0;
		}
	}
	
	timer_check_counter++;
	if(timer_check_counter>=1000){
		emergency_check = true;
		timer_check_counter = 0;
	}
	
	timer_deriv_counter++;
	if(timer_deriv_counter>=10000){
		press_deriv_available = true;
		timer_deriv_counter = 0;
	}
}

void button_isr(int status){
	(void) status;
	button_pressed = true;
}

void uart_isr(uint8_t c){
	if(c == 'f')
		f_pressed = true;
	else if(c == 'c')
		c_pressed = true;
	else if(c == 's')
		s_pressed = true;
	else 
		invalid_character = true;
}

void toggle_filter(){
	f_pressed = false;
	
	filter_state = !filter_state;
	
	if(filter_state)
		filter = FILTER_ON;
	else 
		filter = FILTER_OFF;
	
	bmp280_config(mode, filter);	
}

void alert_off(){
    emergency = false;
     
    timer_emergency_counter = 0;

    out_led_off();

    mode = NORMAL_MODE;
    bmp280_config(mode, filter);
}

void status_report(void){
	s_pressed = false;
	
	uart_print("\r\n****************  STATUS REPORT  **************");
	// mode
	if(mode==SLEEP_MODE)	uart_print("\r\nMode: Sleep");
	else if(mode==NORMAL_MODE) uart_print("\r\nMode: Normal");
	else if(mode==FORCED_MODE) uart_print("\r\nMode: Forced");
	
	// filter
	if(filter==FILTER_ON) uart_print("\r\nFilter: ON");
	else uart_print("\r\nFilter: OFF");
	
	// p0_hpa
	char p0[40];
	snprintf(p0, sizeof(p0), "\r\nReference Pressure (P0) [hPa]: %.2f", p0_hpa);
	uart_print(p0);
}

void touch_button_handler(void){
	
	uart_print("\r\nTOUCH PRESSED\r\n");
	
	touch_button_pressed = false;
	timer_eco_counter = 0;
	timer_active_counter = 0;
	timer_led_counter = 0;
	
	if(active_mode_on)
		mode = NORMAL_MODE;
	else
		mode = FORCED_MODE;
	
	bmp280_config(mode, filter);
}

int32_t adc_T, adc_P, var1, var2, tfine_dbg, T_dbg;

void print_measurements(void){
	
	results = bmp280_read_measurements(p0_hpa); 
				 
	current_temp = ((float)results.temperature)/100.0f;
	current_press = ((float)results.pressure) / 25600.0f;
	
	pressure_buffer[buffer_index] = current_press;
	
	buffer_index++;
	if(buffer_index>=BUFFER_SIZE){
		buffer_full = true;
		buffer_index = 0;
	}
	
	char buff[50];
	snprintf(buff, sizeof(buff), "\r\n Temperature (deg C): %.2f", current_temp);
	uart_print(buff);	
	
	snprintf(buff, sizeof(buff), "\r\n Pressure (hPa): %.2f", current_press);
	uart_print(buff);

	snprintf(buff, sizeof(buff), "\r\n Height (m): %.2f\r\n", results.height);
	uart_print(buff);
}

void print_pressure_buffer(void){	
	char ch[32];
	
	uart_print("\r\n[hPa] ");	
	if(buffer_full){
		for(uint32_t i=buffer_index; i<BUFFER_SIZE; i++){
			snprintf(ch, sizeof(ch), "%.2f ",pressure_buffer[i]);
			uart_print(ch);
		}
	}
	
	for(uint32_t i=0; i<buffer_index; i++){
		snprintf(ch, sizeof(ch), "%.2f ",pressure_buffer[i]);
		uart_print(ch);
	}
	uart_print("\r\n");
}

void toggle_led(void){
	led_state =! led_state;
	leds_set(led_state, 0, 0);
	blinking = false;
}

void button_handler(){
	button_pressed = false;
	if(buffer_index==0)
		p0_hpa = pressure_buffer[BUFFER_SIZE-1];
	else
		p0_hpa = pressure_buffer[buffer_index-1];
}

void check_alert(){
	emergency_check = false;
	pressure_buffer_10s[buffer_10s_index] = current_press;
	
	press_10s = current_press;
	
	if(buffer_10s_index != BUFFER_SIZE-1)
		press_0s = pressure_buffer_10s[buffer_10s_index+1];
	else
		press_0s = pressure_buffer_10s[0];
	
	buffer_10s_index++;
		
	
	if(buffer_10s_index>=BUFFER_SIZE)
		buffer_10s_index = 0;
	
	if(((current_temp > 31.0f) || (current_press - p0_hpa) > 10.0f) || 
			((press_deriv_available) && (((press_0s - press_10s)/10) > 5)))
	{			
		emergency = true;
		out_led_on();
		//my_led();
		mode = SLEEP_MODE;
		bmp280_config(mode, filter);
	}		
}

void control_active(void){
	if(touch_button_pressed)
		touch_button_handler();
	
	if(active_mode_print){
		active_mode_print = false;
		print_measurements();
	}
	
	if(blinking)
		toggle_led();
	
	if(button_pressed)
		button_handler();
	
	if(emergency_check)
		check_alert();
	
	if(c_pressed){
		c_pressed = false;
		
		if(emergency)
			alert_off();
	}
	
	if(print_alert){
		print_alert = false;
		uart_print("\r\n[ALERT] Extreme Conditions Detected!\r\n");
	}
	
	if(f_pressed)
		toggle_filter();
	
	if(s_pressed){
		status_report();
		print_pressure_buffer();
	}
	return;
}

void control_eco(void){
	if(touch_button_pressed)
		touch_button_handler();
	
	if(eco_mode_print){
		eco_mode_print = false;
		bmp280_config(mode, filter);
		print_measurements();
	}
	
	if(blinking)
		toggle_led();
	
	if(button_pressed)
		button_handler();
	
	if(c_pressed){
		c_pressed = false;
		
		if(emergency)
			alert_off();
	}
	
	if(emergency_check)
		check_alert();
	
	if(print_alert){
		print_alert = false;
		uart_print("\r\n[ALERT] Extreme Conditions Detected!\r\n");
	}
	
	if(f_pressed)
		toggle_filter();
	
	if(s_pressed){
		status_report();
		print_pressure_buffer();
	}
	return;
}

int main(void){
	
	uart_init(BAUD);
	uart_set_rx_callback(uart_isr);
	uart_enable();
	
	// 1000 micro_s = 1ms every tone
	timer_init(1000);
	timer_set_callback(timer_isr);
	timer_enable();
	/*
	touch_init();
	gpio_set_callback_2(touch_isr);
	touch_enable();
	*/
	bmp280_init();
	//------------------ debug comm ----------------------
	char msg[160];
	uint8_t id;
  uart_print("\r\nBMP280 SPI ID test started...\r\n");
	
	for(volatile int i = 0; i < 100000; i++){}
	
  id = bmp280_read_reg(BMP280_REGISTER_ID);

  snprintf(msg, sizeof(msg), "BMP280 ID = 0x%02X\r\n", id);
  uart_print(msg);

  if (id == 0x58)
    uart_print("\r\nBMP280 communication OK...\r\n");
  else{
		uart_print("\r\nBMP280 communication FAILED.\r\n");
		return 0;
	}
	//************************** finish ****************************************
	
	bmp280_config(NORMAL_MODE, FILTER_ON); // default settings

	// user button 
	gpio_set_mode(PC_13, Input);
	gpio_set_trigger(PC_13, Rising);
	gpio_set_callback(PC_13, button_isr); 
	
	touch_init();
	gpio_set_callback_2(touch_isr);
	touch_enable();
	
	leds_init();
	
	out_led_init();
	
	__enable_irq();
	
	while(1){
		__WFI();
		
		switch(current_state){
			case active_mode:
				control_active();
				break;
		
			case eco_mode:
				control_eco();
				break;
		
			default:
				control_active();
				break;	
		}
	}
}



