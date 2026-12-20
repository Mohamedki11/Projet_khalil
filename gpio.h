#ifndef GPIO_H
#define GPIO_H

#include "stm32f4xx.h"

#define LED_GREEN   12   // PD12
#define LED_ORANGE  13   // PD13
#define LED_RED     14   // PD14
#define LED_BLUE    15   // PD15

void gpio_config(void);
void led_on(int led);
void led_off(int led);

#endif