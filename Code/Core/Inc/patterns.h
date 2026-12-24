/*
 * patterns.h - Leuchtmuster fuer 1 oder 3 Module mit je 19 LEDs
 */
#ifndef __PATTERNS_H
#define __PATTERNS_H

#include <stdint.h>
#include <stdbool.h>
#include "audio.h"

#define PATTERN_FRAME_MS 20

/* Obergrenzen fuer den geschaetzten LED-Strom */
#define LED_MAX_MA       400   /* mal Anzahl der Module, ... */
#define LED_MAX_MA_TOTAL 1000  /* ... insgesamt aber hoechstens */

/* Einbau bei 3 Modulen. Der Master (erstes Modul der Kette) ist die gruene Lampe
 * unten, dann kommen Gelb und Rot.
 * 1: Module um 180 Grad gedreht (Ausgang J6 oben, kurzer Weg zum naechsten Modul)
 * 0: Module aufrecht (USB-C oben rechts) */
#define MODULES_ROTATED  1

void patterns_init(uint32_t seed, uint8_t module_count);
void patterns_set_modules(uint8_t n);   /* 1 oder 3 */
uint8_t patterns_count(void);
uint8_t patterns_current(void);
bool patterns_is_shuffle(void);
/* Reihenfolge: Zufall -> Muster 1 ... 26 -> Zufall; Musikmuster fuer sich */
void patterns_next(void);
void patterns_toggle_group(void);  /* normale Muster <-> Musikmuster */
void patterns_render(const audio_t *audio, uint8_t brightness_percent);

#endif
