// gfx.h — tela (LovyanGFX), quadro em PSRAM, envio só das linhas que mudaram e ajudas de desenho.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "config.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
 public:
  LGFX() {
    { auto c = _bus.config();
      c.spi_host = SPI2_HOST; c.spi_mode = 0; c.freq_write = 40000000; c.freq_read = 16000000;
      c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = PIN_LCD_SCK; c.pin_mosi = PIN_LCD_MOSI; c.pin_miso = PIN_LCD_MISO; c.pin_dc = PIN_LCD_DC;
      _bus.config(c); _panel.setBus(&_bus); }
    { auto c = _panel.config();
      c.pin_cs = PIN_LCD_CS; c.pin_rst = -1; c.pin_busy = -1;
      c.panel_width = 240; c.panel_height = 320; c.offset_x = 0; c.offset_y = 0; c.offset_rotation = 0;
      c.readable = true; c.invert = true; c.rgb_order = false; c.dlen_16bit = false; c.bus_shared = false;
      _panel.config(c); }
    { auto c = _light.config();
      c.pin_bl = PIN_LCD_BL; c.invert = false; c.freq = 12000; c.pwm_channel = 7;
      _light.config(c); _panel.setLight(&_light); }
    setPanel(&_panel);
  }
};

extern LGFX lcd;
extern LGFX_Sprite fb;      // quadro atual (PSRAM)

// Cores RGB565 a partir de 0xRRGGBB
static inline uint16_t C(uint32_t rgb) { return lgfx::color565((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); }
static inline uint16_t mix565(uint16_t a, uint16_t b, float k) {
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31, br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return ((int)(ar + (br - ar) * k) << 11) | ((int)(ag + (bg - ag) * k) << 5) | (int)(ab + (bb - ab) * k);
}

struct Theme { const char* name; uint32_t bgTop, bgBot, card, cardHi, pri, acc, txt, sub, dim, led; };
static const Theme THEMES[] = {
  { "Aurora", 0x060a1e, 0x16062c, 0x181e3e, 0x2c3460, 0x00dcff, 0xc878ff, 0xffffff, 0x96a5cd, 0x3c466e, 0x19aaff },
  { "Brasa",  0x160604, 0x2c0c06, 0x3a1a14, 0x5c2a1e, 0xff7a28, 0xffd65a, 0xffffff, 0xd7ac96, 0x683e32, 0xff3200 },
  { "Menta",  0x021412, 0x04221a, 0x0e342c, 0x1a5244, 0x28f0aa, 0xb4ff5a, 0xffffff, 0x96d0c0, 0x325c52, 0x1eff5a },
  { "Sakura", 0x1c0816, 0x2a0c24, 0x421c36, 0x662e52, 0xff70b6, 0x8ccdff, 0xffffff, 0xdeacca, 0x663e5c, 0xff2878 },
  { "Mono",   0x08080a, 0x16161a, 0x24242a, 0x3e3e48, 0xececf2, 0xffb63c, 0xffffff, 0x9898a2, 0x484852, 0xaa968c },
  { "Solar",  0x000006, 0x040414, 0x121226, 0x262642, 0xffc61e, 0x46c0ff, 0xffffff, 0x8e98c0, 0x323858, 0xff6e00 },
  { "Oceano", 0x000c1c, 0x001e34, 0x082846, 0x104068, 0x3cc8ff, 0x00ffc8, 0xffffff, 0x8cbedc, 0x28506e, 0x0a96ff },
};
static const int NTHEMES = sizeof(THEMES) / sizeof(THEMES[0]);

// Gradiente vertical em faixas
static inline void vgrad(LGFX_Sprite& s, int x, int y, int w, int h, uint16_t top, uint16_t bot) {
  for (int i = 0; i < h; i += 2) s.fillRect(x, y + i, w, 2, mix565(top, bot, (float)i / h));
}

// Texto sem acentos (as fontes embutidas são ASCII)
String ascii(const String& in);

// Texto com sombra. font: 0 = pequena, 1 = média, 2 = grande
static inline void txt(LGFX_Sprite& s, const String& t, int x, int y, uint16_t col, int font = 0, textdatum_t d = top_left, bool shadow = true) {
  const lgfx::IFont* f = font == 0 ? (const lgfx::IFont*)&fonts::Font0 : font == 1 ? (const lgfx::IFont*)&fonts::FreeSansBold9pt7b : (const lgfx::IFont*)&fonts::FreeSansBold18pt7b;
  s.setFont(f); s.setTextDatum(d); s.setTextSize(1);
  String a = ascii(t);
  if (shadow) { s.setTextColor(0x0000); s.drawString(a, x + 1, y + 1); }
  s.setTextColor(col); s.drawString(a, x, y);
}
