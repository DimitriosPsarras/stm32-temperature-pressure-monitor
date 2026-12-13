#include "touch_button.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_gpio.h"
#include "gpio.h"
#include "platform.h"

uint32_t IRQ_status_2;
uint32_t IRQ_port_num_2;
uint32_t IRQ_pin_index_2;
uint32_t EXTI_port_set_2;
uint32_t prioritygroup_2;
uint32_t priority_2;

static void (*GPIO_callback_2)(int status);
static Pin pin_2 = PC_2;

volatile uint32_t exti2_count = 0;

void touch_init(void){
	GPIO_InitTypeDef GPIO_TouchStructure;
	
	/* GPIOC clock enable */
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	
	/* SYSCFG clock enable: needed for EXTI port mapping */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	
	GPIO_TouchStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_TouchStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_TouchStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_TouchStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_TouchStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
	
	GPIO_Init(GPIOC, &GPIO_TouchStructure);
}

void touch_enable(void){
	gpio_set_trigger_2(Rising);
}

void touch_disable(void){
	gpio_set_trigger_2(None);
}

void gpio_set_callback_2(void (*callback)(int status)){
	
	uint32_t shift;
  uint32_t mask;
	
	__enable_irq();
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
	
	IRQ_status_2 = 0;
	IRQ_port_num_2 = GET_PORT_INDEX(pin_2);
	IRQ_pin_index_2 = GET_PIN_INDEX(pin_2);
	EXTI_port_set_2 = IRQ_port_num_2<<(IRQ_pin_index_2 % 4) * 4;
	
	shift = (IRQ_pin_index_2 % 4) * 4;
  mask = 1UL << IRQ_pin_index_2;
	
	GPIO_callback_2 = callback;
	
	/* Connect PC2 to EXTI2 */
  SYSCFG->EXTICR[IRQ_pin_index_2 / 4] &= ~(0xFUL << shift);
  SYSCFG->EXTICR[IRQ_pin_index_2 / 4] |=  (IRQ_port_num_2 << shift);
    
  /* Clear any old pending flag before enabling NVIC */
  EXTI->PR = mask;
  NVIC_ClearPendingIRQ(EXTI2_IRQn);
	
	//SYSCFG->EXTICR[0]|= EXTI_port_set_2;
	prioritygroup_2 = NVIC_GetPriorityGrouping(); // will return 5
	priority_2 = NVIC_EncodePriority(prioritygroup_2, 1, 1 ); // Pri=1 , SubPri=1
	NVIC_SetPriority(EXTI2_IRQn, priority_2);
	NVIC_EnableIRQ(EXTI2_IRQn);
	
}

void EXTI2_IRQHandler(void){
	
	GPIO_TypeDef* p = ((GPIO_TypeDef*)(AHB1PERIPH_BASE + 0x0400 * IRQ_port_num_2));
	IRQ_status_2 = EXTI->PR>>IRQ_pin_index_2 & 1;
	EXTI->PR|=(1<<IRQ_pin_index_2);
	NVIC_ClearPendingIRQ(EXTI2_IRQn);
	
	if(p->IDR&(1<<IRQ_pin_index_2)){
		GPIO_callback_2(IRQ_pin_index_2);
	}
	/*
	uint32_t mask = 1UL << IRQ_pin_index_2;
	exti2_count++;
	
	if(EXTI->PR & mask){
        
        IRQ_status_2 = 1;
        
        //  Clear EXTI pending flag correctly 
        EXTI->PR = mask;
        
       //  Clear NVIC pending just to be safe
        NVIC_ClearPendingIRQ(EXTI2_IRQn);
        
        if(GPIO_callback_2 != 0){
            GPIO_callback_2(IRQ_pin_index_2);
        }
    }
	*/
}

void gpio_set_trigger_2(TriggerMode trig){
    
    uint32_t pin_index = GET_PIN_INDEX(pin_2);
    uint32_t mask = 1UL << pin_index;
    
    /* Disable interrupt line while configuring */
    EXTI->IMR &= ~mask;

    /* Clear previous trigger selection */
    EXTI->RTSR &= ~mask;
    EXTI->FTSR &= ~mask;

    /* Clear pending flag correctly: write 1 */
    EXTI->PR = mask;
    
    switch(trig){
        case None:
            /* already disabled above */
            break;

        case Rising:
            EXTI->RTSR |= mask;
            EXTI->IMR  |= mask;
            break;

        case Falling:
            EXTI->FTSR |= mask;
            EXTI->IMR  |= mask;
            break;
    }
}