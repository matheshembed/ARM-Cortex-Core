/*
 * led.c
 *
 *  Created on: 07-Dec-2026
 *      Author: mathesh
 */



#include <stdint.h>
#include "led.h"


static void led_pin_init(uint8_t led_no)
{
	/* Clear the 2-bit MODE field, then set 01 = general purpose output */
	*GPIOC_MODER &= ~(GPIO_MODE_MASK << (2U * led_no));
	*GPIOC_MODER |=  (GPIO_MODE_OUTPUT << (2U * led_no));
}

void delay(uint32_t count)
{
  for(uint32_t i = 0 ; i < count ; i++);
}

void led_init_all(void)
{
	/* Enable the GPIOC peripheral clock */
	*RCC_AHB1ENR |= GPIOC_CLK_EN;

	/* Configure PC0 - PC3 as outputs */
	led_pin_init(LED_PC0);
	led_pin_init(LED_PC1);
	led_pin_init(LED_PC2);
	led_pin_init(LED_PC3);

	/* Start with all LEDs OFF */
	led_off(LED_PC0);
	led_off(LED_PC1);
	led_off(LED_PC2);
	led_off(LED_PC3);
}

void led_on(uint8_t led_no)
{
	*GPIOC_ODR |= (1U << led_no);
}

void led_off(uint8_t led_no)
{
	*GPIOC_ODR &= ~(1U << led_no);
}
