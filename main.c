#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include "gpio.h"
#include "debug.h"
#include "can.h"
#include "button.h"
#include "print.h"

void vTaskA(void *p)
{
    while (1)
    {
        print_safe("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n");
        vTaskDelay(50);
    }
}

void vTaskB(void *p)
{
    while (1)
    {
        print_safe("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb\n");
        vTaskDelay(50);
    }
}



void vTaskButton(void *p)
{
    char buf[32];
    int n = 0;
    while (1)
    {
        button_wait();                        // blocked, uses no CPU
        n++;
        GPIOD->ODR ^= (1<<13);                // toggle orange LED
        sprintf(buf, "Button: press %d\n", n);
        debug_send_string(buf);
    }
}


xQueueHandle can_queue;                       // queue between the two tasks

void vTaskCan(void *p)
{
    uint8_t tx[8] = {0}, rx[8];
    uint8_t len;
    uint16_t id;
    while (1)
    {
        tx[0]++;                              // new counter value
        can_send(CAN1, 0x100, tx, 1);         // CAN1 sends
        vTaskDelay(2);                        // let the frame arrive
        if (can_receive(CAN2, &id, rx, &len)) // CAN2 got it?
        {
            debug_send_string("CAN: before send\n");
            xQueueSendToBack(can_queue, &rx[0], 0);   // copy 1 byte into the queue, no wait
            debug_send_string("CAN: after send\n");
        }
        vTaskDelay(500);
    }
}

void vTaskLed(void *p)
{
    uint8_t value;
    char buf[32];
    while (1)
    {
        xQueueReceive(can_queue, &value, portMAX_DELAY);  // blocked until data arrives
        sprintf(buf, "LED: got %d\n", value);
        debug_send_string(buf);
        GPIOD->ODR ^= (1<<12);                // toggle green LED
    }
}

int main(void)
{
    gpio_config();
    can_config();
    can_queue = xQueueCreate(5, sizeof(uint8_t));         // 5 items of 1 byte
    //xTaskCreate(vTaskCan, "CAN", 256, NULL, 2, NULL);
    //xTaskCreate(vTaskLed, "LED", 256, NULL, 1, NULL);
	
    button_config();
    xTaskCreate(vTaskButton, "BTN", 256, NULL, 3, NULL);


    print_config();
    xTaskCreate(vTaskA, "A", 128, NULL, 1, NULL);
    xTaskCreate(vTaskB, "B", 128, NULL, 1, NULL);
	
    vTaskStartScheduler();
    while (1);
}