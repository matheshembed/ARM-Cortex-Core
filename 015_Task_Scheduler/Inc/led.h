/*
 * led.h
 *
 *  Created on: 07-Dec-2026
 *      Author: mathesh
 */


#ifndef LED_H_
#define LED_H_

#include <stdint.h>

/*
 * NUCLEO-F446RE has only one on-board LED (PA5), so the four LEDs used by
 * this scheduler exercise are external LEDs / logic-analyzer channels on
 * GPIOC.  On the Nucleo-64 board these pins are available on the Arduino
 * header:
 *
 *   LED_PC0 -> PC0 -> Arduino A0
 *   LED_PC1 -> PC1 -> Arduino A1
 *   LED_PC2 -> PC2 -> Arduino A2
 *   LED_PC3 -> PC3 -> Arduino A3
 */
#define LED_PC0  0
#define LED_PC1  1
#define LED_PC2  2
#define LED_PC3  3

/*
 * Memory-mapped registers of the STM32F446RETx (NUCLEO-F446RE).
 * RCC_AHB1ENR : clock enable register (bit GPIOC_CLK_EN enables GPIOC)
 * GPIOC_MODER : mode register, 2 bits per pin (01 = general purpose output)
 * GPIOC_ODR   : output data register, 1 bit per pin (1 = pin high)
 */
#define RCC_AHB1ENR      ((volatile uint32_t *)0x40023830U)
#define GPIOC_MODER      ((volatile uint32_t *)0x40020800U)
#define GPIOC_ODR        ((volatile uint32_t *)0x40020814U)

#define GPIOC_CLK_EN     (1U << 2)   /* GPIOCEN bit in RCC_AHB1ENR */
#define GPIO_MODE_MASK   (3U)        /* 2-bit MODE field mask      */
#define GPIO_MODE_OUTPUT (1U)        /* 01 = output mode           */

#define DELAY_COUNT_1MS 		 1250U
#define DELAY_COUNT_1S  		(1000U * DELAY_COUNT_1MS)
#define DELAY_COUNT_500MS  		(500U  * DELAY_COUNT_1MS)
#define DELAY_COUNT_250MS 		(250U  * DELAY_COUNT_1MS)
#define DELAY_COUNT_125MS 		(125U  * DELAY_COUNT_1MS)

void led_init_all(void);
void led_on(uint8_t led_no);
void led_off(uint8_t led_no);
void delay(uint32_t count);

#endif /* LED_H_ */
