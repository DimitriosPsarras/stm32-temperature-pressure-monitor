#include "uart.h"
#include "platform.h"
#include "timer.h"
#include "gpio.h"
#include "leds.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define BUFFER_SIZE 16  // 16 8-bit chars
#define BAUD 115200


// Two states
typedef enum{
	NOT_HALT,
	HALT
} sys_state;

sys_state current_state = NOT_HALT;
sys_state previous_state; 

// Flags for non-blocking control
volatile bool command_completed = false;
volatile bool invalid_character = false;
volatile bool command_overflow = false;
volatile bool input_active = false;	// user is writing profile before enter
volatile bool got_char = false;	// uart got character control calls handler
//
volatile bool timeout = false;	// true after 4 seconds

volatile bool timeout_unlock = false;

// led timer flags
volatile bool enter_pressed = false;
volatile bool prof_loop = false;
volatile bool new_digit = false;
volatile bool blinking = false;
volatile bool led_state = false;

// uart halt
volatile bool char_locked = false;
volatile bool halt_enter_pressed = false;
volatile bool password_ovf = false;
// e-stop
volatile bool e_stop = false;
volatile bool try_unlock = false;

volatile bool unlock_active = false;


// Buffers
volatile char buffer[BUFFER_SIZE];	// input buffer
volatile char current_profile[BUFFER_SIZE]; // current buffer
volatile uint32_t buffer_index;
volatile uint32_t current_prof_idx;
volatile uint32_t length_size;

// Timer uart
volatile uint32_t timer_counter;

// Timer led
volatile uint32_t timer_digit_counter;	// 2s
volatile uint32_t timer_led_counter;	// blinking counter
volatile uint32_t num; // ascii digit to number
volatile uint32_t blink_time;	

// Timer unlock
volatile uint32_t timer_unlock_counter;

// button counter
volatile uint32_t button_counter = 0;


// ISR for UART receive 
void uart_rx_isr(uint8_t c)
{
	/////////// HALT UART ISR //////////
	if(e_stop){
    if(c == '\r' || c == '\n'){
        buffer[buffer_index] = '\0';
        halt_enter_pressed = true;
    } else {
        if(buffer_index < BUFFER_SIZE - 1){
            buffer[buffer_index] = c;
            buffer_index++;
            char_locked = true;
        } else {
            password_ovf = true;
        }
    }
    return;
	}
	//////////  NOT HALT UART ISR /////
	
	if(c == '\r' || c == '\n'){
		buffer[buffer_index] = '\0';	// Value might change
		// flags handling
		command_completed = true;
		input_active = false;
		enter_pressed = true;
	}
	else {
		got_char = true;
		input_active = true;
		command_completed = false;
		
		if((c >= '0' && c <= '9') || c=='-'){	
			if(buffer_index < BUFFER_SIZE - 1){
				buffer[buffer_index] = c;	
				buffer_index++;	// go to next open buffer case for next char
			} 
			else 
				command_overflow = true;
		}
		else
			invalid_character = true;
	}
	
	timer_counter = 0;
	
	
	return;
}


void uart_isr_handler(void)
{	
	
	got_char = false;
	
	if(invalid_character){
		uart_print("\r\n[ERROR] INVALID CHARACTER ONLY DIGITS. CONTINUE PROFILE: \t");
		invalid_character = false;
	}
	else if(command_overflow){
		uart_print("\r\n[ERROR] BUFFER OVERFLOW DETECTED. PRESS ENTER. \t");
		command_overflow = false;
	}
	return;
}


void timer_isr(void)
{
	// UNLOCK FIVE SECONDS
	if(unlock_active){
		timer_unlock_counter++;
	
		if(timer_unlock_counter >= 5000) 
			timeout_unlock = true;
		 
		return;
	}
	
	// UART TIMING
	if(input_active)
	{
		timer_counter++ ;
		
		if (timer_counter <4000)
			timeout = false;		
		else{  
			timeout = true;
			input_active = false;
		}
	}
	
	// LED BLINKING TIMING
	if(enter_pressed){
		timer_digit_counter++;
		 
    if(blink_time > 0) {
			timer_led_counter++;
      if(timer_led_counter >= blink_time) {
				blinking = true;
        timer_led_counter = 0;
			}
		}
		
		if(timer_digit_counter >= 2000) {
			timer_digit_counter = 0;
      timer_led_counter = 0;
      new_digit = true; 		
		}
		
	} 
		
	return;
}


void uart_timer_handler(void)
{
	timeout = false;
	
	for(uint32_t i=0; i < buffer_index+1; i++)  
		buffer[i] = '\0'; //cancel sequence
	
	buffer_index = 0;
	
	uart_print("\r\n[ERROR] TIMEDOUT. INPUT SEQUENCE AGAIN: \t");
	return;
}	
	

void buffer_handler(void)
{
	length_size = buffer_index;
	buffer_index = 0;
	
	command_completed = false;
	prof_loop = false;
	
	for(uint32_t i=0; i < length_size+1; i++){
		current_profile[i] = buffer[i];
		buffer[i] = '\0'; // empty input buffer
	}
	
	if(length_size!=0 && current_profile[length_size-1]=='-'){
		length_size -= 1;
		prof_loop = true;
	}
	
	current_prof_idx =0;
	
	return;
}	


void digit_handler(void){
	new_digit = false;
	
	 if(length_size == 0)
   {
		 enter_pressed = false;
     leds_set(0, 0, 0);
     uart_print("\r\n[ERROR] EMPTY PROFILE. ENTER PROFILE: \t");
     return;
   }
	
	if(current_prof_idx >= length_size)
  {
		if(prof_loop){
			current_prof_idx = 0;
    }
    else{
			enter_pressed = false;
      leds_set(0, 0, 0);
      uart_print("\r\n[INFO] PROFILE COMPLETED. ENTER NEW PROFILE: \t");
      return;
    }
  }
	
	num = current_profile[current_prof_idx] - '0';
	
	if(num==0){
		blink_time = 0;
		leds_set(0,0,0);
	}
	else blink_time = 1000/(2*num);
	
	current_prof_idx++;
	
	return;
}


void toggle_led(void){
    led_state = !led_state;   
    leds_set(led_state, 0, 0); 
    blinking = false;
}
	

void control(void)
{
	if(got_char)
		uart_isr_handler();
	
	if(timeout)
		uart_timer_handler();
	
	if(command_completed){
		buffer_handler();
		digit_handler();
	}
	
	if(new_digit)
		digit_handler();
	
	if(blinking)
		toggle_led();
}


void button_isr(int status){
	status = 13;
	
	e_stop = true; 
	button_counter++;
	
	if(button_counter>1){
		try_unlock = true;
		unlock_active = true;
	}
	
	return;
}


void transition_handler(){
	
	input_active = false;
  enter_pressed = false;
  blinking = false;
  led_state = false;
  new_digit = false;
	timer_disable();
	
	for(uint32_t i=0; i<=buffer_index; i++)
		buffer[i] = '\0';
	
	buffer_index = 0;
	
	leds_set(1,0,0);
	uart_print("\r\n[INFO] LOCKED. \t");
	return;
}


void uart_locked(){
	
	char_locked = false;
	
	// delete character entered
	buffer[buffer_index] = '\0';  
	buffer_index = 0;  // always zero
	
	uart_print("\r\n[ERROR] SYSTEM LOCKED. \t");
	return;
}

void start_unlock (){
	try_unlock = false;
	
	uart_print("\r\nOverride requested. Awaiting password...\r\nPASSWORD: \t");
	
	
	timer_enable();	// Enable timer module
	
	return;
}

void user_unlock(void){
	halt_enter_pressed = false;
	
	if(strcmp((char*)buffer, "UNLOCK")==0){
		leds_set(0,0,0);
		
		e_stop = false;
		unlock_active = false;
		led_state = false;

		button_counter = 0;
		timer_unlock_counter = 0;
		
		uart_print("\r\n[INFO] SYSTEM UNLOCKED SUCCESSFULLY. ENTER PROFILE: \t");
	}
	else
		uart_print("\r\n[ERROR] WRONG PASSWORD. TRY AGAIN: \t");
	
	for(uint32_t i=0; i<buffer_index; i++)
			buffer[i] = '\0';
		
	buffer_index = 0;
	
	return;
}


void timeout_user_unlock(void){	
	timeout_unlock = false;
	unlock_active = false;
	
	timer_unlock_counter = 0;
	
	uart_print("\r\n[ERROR] TIME OUT. SYSTEM LOCKED. FOR UNLOCK PRESS THE BUTTON AGAIN... \t");
	
	button_counter = 1; 
	
	return;
}


void control_halt(void){
	
	// LOCKED
	
	// 1st function transition not_halt to halt
	// init halt state
	if(previous_state == NOT_HALT)
		transition_handler();
	
	// 2nd function
	// UART received character (flag check)
	// print message and delete char from buffer
	if (char_locked && button_counter==1)
		uart_locked();
	
	// USER WANTS TO UNLOCK
	
	// 3rd function 
	// counter from button_isr is 2 
	// open flag pos -> print message and enable timer
	if(try_unlock)
		start_unlock();
	
	// 4th function
	// user timed out 5 sec passed
	// halt is the state still and why delete everything
	// buffer and indx
	// timeout and open flag go false
	if(timeout_unlock)
		timeout_user_unlock();
	
	// 5th function
	// READS from buffer unlock 
	// enter was pressed before 5s passed
	// estop false -> go to state not_halt
	// open flag false to close not_halt timer counter 
	if(halt_enter_pressed && unlock_active) 
		user_unlock();
	else if (halt_enter_pressed && !unlock_active)
		uart_print("\r\n[ERROR] SYSTEM LOCKED. \t");
	else if(password_ovf){
		password_ovf = false;
		uart_print("\r\n[ERROR] PASSWORD OVERFLOW PRESS ENTER. \t");
	}
	
}


int main(void)
{	
	uart_init(BAUD);	// Initialize UART
	uart_set_rx_callback(uart_rx_isr);	// Set the UART receive callback function
	uart_enable(); 	// Enable UART module 
	
	// 1000 micro_s = 1 ms every tone
	timer_init(1000);	//	Initialize timer for UART
	timer_set_callback(timer_isr);
	timer_enable();	// Enable timer module
	
	leds_init();	// Initialize leds
	
	gpio_set_mode(PC_13, Input);
	gpio_set_trigger(PC_13, Rising); // LOW TO HIGH
	gpio_set_callback(PC_13, button_isr); 
	
	NVIC_SetPriority(EXTI15_10_IRQn, 0);
	NVIC_SetPriority(SysTick_IRQn, 1);
	NVIC_SetPriority(USART2_IRQn, 2);
	
	__enable_irq();	// Enable interrupts
	
	while(1)
	{
		__WFI();
		
		if(e_stop){
			previous_state = current_state;
			current_state = HALT;
		} else{
			previous_state = current_state;
			current_state = NOT_HALT;
		}
		
		switch(current_state){
			case NOT_HALT:
				control();
				break;
			
			case HALT:
				control_halt();
				break;
			
			default:
				control();
				break;
		}
	}
}