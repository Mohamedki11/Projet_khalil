#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "print.h"

#define PRINT_SLOW  1                         // 1 = test only: slow like a UART. Set 0 later

static xSemaphoreHandle print_mutex;

void print_config(void)
{
    print_mutex = xSemaphoreCreateMutex();    // created free
}

void print_safe(char *s)
{
    volatile uint32_t i;
    xSemaphoreTake(print_mutex, portMAX_DELAY);   // wait until no other task is printing
    while (*s)
    {
        ITM_SendChar(*s++);                   // one character to the debug output
#if PRINT_SLOW
        for (i = 0; i < 5000; i++);           // test only: ~0.25 ms per char, so a line lasts longer than a tick
#endif
    }
    xSemaphoreGive(print_mutex);              // let the next task print
}