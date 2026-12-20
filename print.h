#ifndef PRINT_H
#define PRINT_H

void print_config(void);       // create the mutex (before the scheduler)
void print_safe(char *s);      // print a whole string, never mixed with another task

#endif