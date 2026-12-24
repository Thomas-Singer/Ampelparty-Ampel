/*
 * button.c - Taster zwischen PA5 und GND, Modul-Jumper zwischen PA6 und GND,
 * beide mit internem Pull-up
 */
#include "button.h"
#include "main.h"
#include <stdbool.h>

#define DEBOUNCE_MS 20
#define LONG_MS     800

void button_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_5 | GPIO_PIN_6;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &gpio);
}

uint8_t module_count(void)
{
  return HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6) == GPIO_PIN_RESET ? 3 : 1;
}

/* SHORT kommt beim Loslassen, LONG sobald LONG_MS erreicht sind. */
button_event_t button_poll(void)
{
  static bool raw, pressed, long_sent;
  static uint32_t changed, since;
  uint32_t now = HAL_GetTick();
  bool in = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_5) == GPIO_PIN_RESET;

  if (in != raw) {
    raw = in;
    changed = now;
  }
  if (raw != pressed && now - changed >= DEBOUNCE_MS) {
    pressed = raw;
    if (pressed) {
      since = now;
      long_sent = false;
    } else if (!long_sent) {
      return BUTTON_SHORT;
    }
  }
  if (pressed && !long_sent && now - since >= LONG_MS) {
    long_sent = true;
    return BUTTON_LONG;
  }
  return BUTTON_NONE;
}
