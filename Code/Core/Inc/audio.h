/*
 * audio.h - Mikrofon an PA0 (ADC_IN0)
 */
#ifndef __AUDIO_H
#define __AUDIO_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
  uint8_t level;   /* Gesamtpegel 0..255, automatisch ausgesteuert */
  uint8_t bass;    /* Anteil unter ca. 200 Hz, 0..255 */
  uint8_t treble;  /* Anteil darueber, 0..255 */
  bool    beat;    /* true fuer genau einen Frame je Bassschlag */
} audio_t;

void audio_init(void);
void audio_poll(void);             /* so oft wie moeglich aufrufen */
void audio_frame(audio_t *out);    /* einmal pro Frame aufrufen */

uint32_t audio_noise(void);        /* Rauschen als Startwert fuer den Zufall */

#endif
