#ifndef CAN_H
#define CAN_H

#include "stm32f4xx.h"

void can_config(void);
int  can_send(CAN_TypeDef *can, uint16_t id, uint8_t *data, uint8_t len);
int  can_receive(CAN_TypeDef *can, uint16_t *id, uint8_t *data, uint8_t *len);

#endif