#include "debug.h"

void debug_send_string(char *str)
{
    while (*str)
    {
        ITM_SendChar(*str);   // one character to the debugger, through SWO (PB3)
        str++;
    }
}