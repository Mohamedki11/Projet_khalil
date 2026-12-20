#ifndef BUTTON_H
#define BUTTON_H

void button_config(void);   // PA0 blue button, interrupt on press
void button_wait(void);     // block the calling task until a press

#endif