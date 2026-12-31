// Small 5 V water pump for Wokwi. It runs while its VCC pin gets power through the relay.
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

#define RGB(r, g, b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

typedef struct {
  pin_t vcc;
  uint32_t w, h;
  buffer_t fb;
  uint32_t step;
  int running;   // -1 = not drawn yet
} chip_state_t;

static void draw(chip_state_t *c, int on) {
  for (uint32_t y = 0; y < c->h; y++) {
    for (uint32_t x = 0; x < c->w; x++) {
      uint32_t color = RGB(45, 50, 60);                                               // background
      if (x >= 30 && x < 95 && y >= 25 && y < 72) color = RGB(240, 240, 235);         // body
      if (x >= 10 && x < 30 && y >= 32 && y < 46) color = RGB(215, 215, 210);         // outlet pipe
      if (on && x < 10 && y >= 35 && y < 43 && (x + c->step * 3) % 6 < 4) color = RGB(60, 150, 255);   // water
      int dx = (int)x - 62, dy = (int)y - 48, r2 = dx * dx + dy * dy;
      if (r2 < 18 * 18) color = on ? RGB(40, 120, 230) : RGB(150, 150, 150);          // rotor
      if (r2 < 16 * 16) {
        int blade = (c->step % 2) ? (abs(dx) < 3 || abs(dy) < 3) : (abs(dx - dy) < 4 || abs(dx + dy) < 4);
        if (blade) color = RGB(255, 255, 255);
      }
      if (x >= 90 && x < 104 && y >= 6 && y < 18) color = on ? RGB(40, 220, 90) : RGB(200, 50, 50);    // ON / OFF light
      buffer_write(c->fb, (y * c->w + x) * 4, &color, 4);
    }
  }
}

static void update(void *user_data) {
  chip_state_t *c = (chip_state_t *)user_data;
  int on = pin_read(c->vcc) == HIGH;
  if (on != c->running) printf("Water pump: %s\n", on ? "RUNNING" : "stopped");
  if (on || on != c->running) {
    c->running = on;
    c->step++;
    draw(c, on);
  }
}

void chip_init(void) {
  chip_state_t *c = (chip_state_t *)malloc(sizeof(chip_state_t));
  c->vcc = pin_init("VCC", INPUT_PULLDOWN);   // no power when the relay is open
  c->fb = framebuffer_init(&c->w, &c->h);
  c->step = 0;
  c->running = -1;
  const timer_config_t cfg = { .callback = update, .user_data = c };
  timer_t t = timer_init(&cfg);
  timer_start(t, 200000, true);   // every 0.2 s
  update(c);
}
