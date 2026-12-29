// config.h — pinos da ES3C28P e valores padrão do Relógio Construtor.
#pragma once
#include <Arduino.h>

// Tela ILI9341V (SPI)
#define PIN_LCD_CS   10
#define PIN_LCD_DC   46
#define PIN_LCD_SCK  12
#define PIN_LCD_MOSI 11
#define PIN_LCD_MISO 13
#define PIN_LCD_BL   45

// Toque FT6336G e codec ES8311 dividem o mesmo I2C
#define PIN_I2C_SDA  16
#define PIN_I2C_SCL  15
#define PIN_TP_RST   18
#define PIN_TP_INT   17
#define TP_ADDR      0x38
#define ES8311_ADDR  0x18

// Áudio I2S
#define PIN_I2S_MCLK 4
#define PIN_I2S_BCLK 5
#define PIN_I2S_LRCK 7
#define PIN_I2S_DOUT 8
#define PIN_I2S_DIN  6
#define PIN_AMP_EN   1     // nível baixo liga o amplificador

#define PIN_RGB      42    // LED WS2812
#define PIN_BAT_ADC  9
#define PIN_BOOT     0

// Cartão microSD (SDIO)
#define PIN_SD_CLK   38
#define PIN_SD_CMD   40
#define PIN_SD_D0    39
#define PIN_SD_D1    41
#define PIN_SD_D2    48
#define PIN_SD_D3    47

// Tela virtual
#define SW 320
#define SH 240
#define SB 24              // barra de status
#define CH (SH - SB)       // área de conteúdo: 320 x 216

// Fuso padrão: Brasília (UTC-3, sem horário de verão)
#define TZ_DEFAULT "<-03>3"
#define AP_NAME    "Relogio-Construtor"
#define MDNS_NAME  "relogio"
