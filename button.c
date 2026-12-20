#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "button.h"

static xSemaphoreHandle button_sem;           // given by the ISR, taken by a task

void button_config(void)
{
    vSemaphoreCreateBinary(button_sem);       // FreeRTOS 7: created already given
    xSemaphoreTake(button_sem, 0);            // empty it once, so no fake first press

    RCC->AHB1ENR |= (1<<0);                   // GPIOA clock
    RCC->APB2ENR |= (1<<14);                  // SYSCFG clock (pin -> EXTI routing)
    GPIOA->MODER &= ~(3<<0);                  // PA0 input
    SYSCFG->EXTICR[0] &= ~(0xF<<0);           // EXTI0 <- port A
    EXTI->IMR  |= (1<<0);                     // line 0 can interrupt
    EXTI->RTSR |= (1<<0);                     // rising edge = button pressed
    NVIC_SetPriority(EXTI0_IRQn, 6);          // >= 5: allowed to call FreeRTOS
    NVIC_EnableIRQ(EXTI0_IRQn);
}

void button_wait(void)
{
    while (GPIOA->IDR & (1<<0))           // PA0 = 1: previous press still held
        vTaskDelay(10);                   // check again in 10 ms (task blocked, no CPU)
    vTaskDelay(20);                       // let the release bounce finish
    xSemaphoreTake(button_sem, 0);        // throw away gives from the old press/release bounces
    xSemaphoreTake(button_sem, portMAX_DELAY);   // wait for a new, real press
}
void EXTI0_IRQHandler(void)
{
    portBASE_TYPE woken = pdFALSE;
    if (EXTI->PR & (1<<0))                    // is it our line?
    {
        EXTI->PR = (1<<0);                    // clear flag (write 1), else the ISR repeats forever
        xSemaphoreGiveFromISR(button_sem, &woken);  // wake the waiting task
        portYIELD_FROM_ISR(woken);            // switch now if that task has higher priority
    }
}