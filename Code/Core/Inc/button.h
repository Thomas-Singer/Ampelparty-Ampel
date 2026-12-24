/*
 * button.h - Taster zwischen PA5 und GND, Modul-Jumper zwischen PA6 und GND
 */
#ifndef __BUTTON_H
#define __BUTTON_H

#include <stdint.h>

typedef enum { BUTTON_NONE, BUTTON_SHORT, BUTTON_LONG } button_event_t;

void button_init(void);
button_event_t button_poll(void);
uint8_t module_count(void);   /* Jumper offen: 1 Modul, gesteckt: 3 Module */

#endif
