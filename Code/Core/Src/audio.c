/*
 * audio.c - Mikrofon an PA0 (ADC_IN0)
 *
 * Der ADC wird direkt ueber Register angesprochen. Dadurch braucht das Projekt
 * den HAL-ADC-Treiber nicht und die .ioc-Datei bleibt unveraendert.
 *
 * Abtastrate: 26 MHz / 4 / 173 Takte / 4-fach Oversampling = ca. 9,4 kHz
 */
#include "audio.h"
#include "main.h"

#define FRAME_MS         20
#define BEAT_PAUSE_MS    340  /* hoechstens ca. 3 Blitze pro Sekunde */

/* Pegel in ADC-Schritten, darunter gilt das Signal als Stille */
#define NOISE_LEVEL      24
#define NOISE_BAND       12

typedef struct {
  int32_t peak;   /* Spitze im laufenden Frame */
  int32_t max;    /* Referenz der automatischen Aussteuerung */
  int32_t noise;
  uint8_t out;
} band_t;

static band_t level  = { 0, 0, NOISE_LEVEL, 0 };
static band_t bass   = { 0, 0, NOISE_BAND, 0 };
static band_t treble = { 0, 0, NOISE_BAND, 0 };

static int32_t dc = -1;        /* Ruhepegel * 1024 */
static int32_t lp1, lp2;       /* Tiefpass, Werte * 16 */
static int32_t bass_avg;       /* mittlerer Bass * 16 */
static uint16_t beat_pause;

void audio_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_0;
  gpio.Mode = GPIO_MODE_ANALOG;
  gpio.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &gpio);

  __HAL_RCC_ADC_CLK_ENABLE();
  ADC1->CFGR2 = ADC_CFGR2_CKMODE_1                       /* PCLK / 4 */
              | ADC_CFGR2_OVSE | ADC_CFGR2_OVSR_0        /* 4-fach */
              | ADC_CFGR2_OVSS_1;                        /* >> 2 */
  ADC1->CR = ADC_CR_ADVREGEN;
  HAL_Delay(2);                                          /* Regler einschwingen */
  ADC1->CR |= ADC_CR_ADCAL;
  while (ADC1->CR & ADC_CR_ADCAL) {}
  HAL_Delay(1);

  ADC1->SMPR = ADC_SMPR_SMP1;                            /* 160,5 Takte */
  ADC1->CFGR1 = ADC_CFGR1_CONT | ADC_CFGR1_OVRMOD;
  ADC1->ISR = ADC_ISR_CCRDY;
  ADC1->CHSELR = ADC_CHSELR_CHSEL0;
  while (!(ADC1->ISR & ADC_ISR_CCRDY)) {}

  ADC1->ISR = ADC_ISR_ADRDY;
  ADC1->CR |= ADC_CR_ADEN;
  while (!(ADC1->ISR & ADC_ISR_ADRDY)) {}
  ADC1->CR |= ADC_CR_ADSTART;
}

/* mischt die untersten Bits von 256 Messungen, dauert ca. 30 ms */
uint32_t audio_noise(void)
{
  uint32_t h = 2166136261u;

  for (uint16_t i = 0; i < 256; i++) {
    while (!(ADC1->ISR & ADC_ISR_EOC)) {}
    h = (h ^ (ADC1->DR & 0xFFF)) * 16777619u;
  }
  return h;
}

static void track_peak(band_t *b, int32_t v)
{
  if (v < 0) v = -v;
  if (v > b->peak) b->peak = v;
}

void audio_poll(void)
{
  int32_t x, ac;

  if (!(ADC1->ISR & ADC_ISR_EOC)) return;
  x = (int32_t)(ADC1->DR & 0xFFF);                       /* loescht EOC */

  if (dc < 0) dc = x * 1024;
  dc += x - dc / 1024;                                   /* Gleichanteil */
  ac = x - dc / 1024;

  lp1 += (ac * 16 - lp1) / 8;
  lp2 += (lp1 - lp2) / 8;

  track_peak(&level, ac);
  track_peak(&bass, lp2 / 16);
  track_peak(&treble, ac - lp1 / 16);
}

static uint8_t band_update(band_t *b)
{
  int32_t v = b->peak - b->noise;
  int32_t min = b->noise * 3;

  if (v < 0) v = 0;
  b->peak = 0;

  /* Aussteuerung: sofort hoch, ueber einige Sekunden wieder herunter */
  if (v > b->max) b->max = v;
  else b->max -= b->max / 256 + 1;
  if (b->max < min) b->max = min;

  v = v * 255 / b->max;
  if (v > 255) v = 255;
  /* schnell ansteigen, weich abfallen */
  if (v >= b->out) b->out = (uint8_t)v;
  else b->out -= (uint8_t)((b->out - v + 3) / 4);
  return b->out;
}

void audio_frame(audio_t *out)
{
  int32_t raw = bass.peak;

  out->beat = false;
  if (beat_pause >= FRAME_MS) beat_pause -= FRAME_MS;
  else if (raw > 2 * NOISE_BAND && raw * 16 > bass_avg * 3 / 2) {
    out->beat = true;
    beat_pause = BEAT_PAUSE_MS;
  }
  bass_avg += (raw * 16 - bass_avg) / 16;

  out->level  = band_update(&level);
  out->bass   = band_update(&bass);
  out->treble = band_update(&treble);
}
