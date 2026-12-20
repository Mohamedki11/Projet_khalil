#include "gpio.h"

void gpio_config(void)
{
    RCC->AHB1ENR |= (1<<3);       // clock for port D
    GPIOD->MODER |= (0x55<<24);   // PD12 to PD15 as outputs (01 each)
}

void led_on(int led)
{
    GPIOD->ODR |= (1<<led);
}

void led_off(int led)
{
    GPIOD->ODR &= ~(1<<led);
}