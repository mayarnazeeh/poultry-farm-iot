// Water Level Sensor (Model S) for Wokwi.
// S pin: analog voltage that rises with the water level.
// In Wokwi the ESP32 ADC reads 0-5 V as 0-4095, so a healthy sensor stays below 5 V.
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

#define FULL_VOLTS   4.52f   // 100% water: about 3700 on the ADC (= WATER_RAW_FULL in config.h)
#define FAULT_VOLTS  5.0f    // ADC maximum (4095): water.h reports fault 2
#define RGB(r, g, b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

typedef struct {
  pin_t out;
  uint32_t level, fault;
  uint32_t w, h;
  buffer_t fb;
  uint32_t last;
} chip_state_t;

static void draw(chip_state_t *c, uint32_t level, uint32_t fault) {
  uint32_t top = 35, bottom = c->h - 5;
  uint32_t water = bottom - (bottom - top) * level / 100;
  for (uint32_t y = 0; y < c->h; y++) {
    for (uint32_t x = 0; x < c->w; x++) {
      uint32_t color = RGB(200, 35, 40);                                    // red board
      if (y >= top && y < bottom && x >= 8 && x < c->w - 8 && x % 8 < 3)
        color = RGB(225, 225, 225);                                         // metal lines
      if (y >= water && y < bottom) color = (color == RGB(225, 225, 225)) ? RGB(150, 205, 255) : RGB(30, 110, 220);
      if (y > 10 && y < 24 && x > 30 && x < 50) color = fault ? RGB(255, 210, 0) : RGB(30, 30, 30);
      buffer_write(c->fb, (y * c->w + x) * 4, &color, 4);
    }
  }
}

static void update(void *user_data) {
  chip_state_t *c = (chip_state_t *)user_data;
  uint32_t level = attr_read(c->level), fault = attr_read(c->fault);
  if (level > 100) level = 100;
  pin_dac_write(c->out, fault ? FAULT_VOLTS : FULL_VOLTS * level / 100.0f);
  uint32_t now = level * 2 + (fault ? 1 : 0);
  if (now != c->last) {
    c->last = now;
    draw(c, level, fault);
  }
}

void chip_init(void) {
  chip_state_t *c = (chip_state_t *)malloc(sizeof(chip_state_t));
  c->out = pin_init("S", ANALOG);
  c->level = attr_init("level", 50);
  c->fault = attr_init("fault", 0);
  c->fb = framebuffer_init(&c->w, &c->h);
  c->last = 0xFFFFFFFF;
  const timer_config_t cfg = { .callback = update, .user_data = c };
  timer_t t = timer_init(&cfg);
  timer_start(t, 100000, true);   // every 0.1 s
  update(c);
}
