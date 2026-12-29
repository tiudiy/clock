// Alternativa: C3 soldado nos 12 contatos dos botões, com o controle aberto. Dorme após 5 minutos; Start acorda.
// Cada botão liga um pino ao GND (comum). Se a placa do controle for em matriz, muda a leitura em readButtons().
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "pad_tx.h"

// Ordem dos bits do pad_proto.h. O GPIO9 fica livre: em nível baixo ao ligar, o C3 entra em gravação.
// GPIO2 e GPIO8 também são lidos ao ligar, por isso ficam em botões que ninguém segura nessa hora.
//                         cima baixo esq dir A  B  X   Y   L   R  Select Start
static const uint8_t PIN[12] = {0, 1, 4, 5, 6, 7, 10, 20, 21, 8, 2, 3};
static const gpio_num_t WAKE = GPIO_NUM_3;           // Start acorda (só GPIO0 a 5 acordam do sono profundo)
static const uint32_t SLEEP_MS = 5UL * 60 * 1000, DEBOUNCE_MS = 5;

static uint16_t readButtons() {
  static uint16_t stable = 0; static uint32_t t[12];
  uint32_t now = millis();
  for (int i = 0; i < 12; i++) {                     // reage na hora e ignora o repique depois
    bool on = digitalRead(PIN[i]) == LOW;
    if (on != (bool)(stable >> i & 1) && now - t[i] >= DEBOUNCE_MS) { stable ^= 1 << i; t[i] = now; }
  }
  return stable;
}

static void goSleep() {
  Serial.println("dormindo; Start acorda"); Serial.flush();
  esp_now_deinit(); WiFi.mode(WIFI_OFF);
  while (digitalRead(WAKE) == LOW) delay(10);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << WAKE, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);                              // USB do C3; não usa os pinos 20 e 21
  Serial.setTxTimeoutMs(0);
  for (uint8_t p : PIN) pinMode(p, INPUT_PULLUP);
  padBegin();
}

void loop() {
  static uint32_t lastUse = 0;
  uint16_t m = readButtons();
  static uint16_t shown = 0;
  if (m != shown) { shown = m; Serial.printf("usb %03x\n", m); }
  if (m) lastUse = millis();
  if (millis() - lastUse > SLEEP_MS) goSleep();
  padUpdate(m);
  delay(1);
}
