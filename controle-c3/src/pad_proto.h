// pad_proto.h — mensagens entre o controle (ESP32-C3) e o relógio (ESP32-S3) por ESP-NOW.
// O mesmo arquivo existe nos dois projetos: mude nos dois.
#pragma once
#include <stdint.h>
static const uint32_t PAD_MAGIC = 0x31434E53;               // "SNC1"
enum : uint8_t { PAD_HELLO = 1, PAD_WELCOME = 2, PAD_STATE = 3, PAD_PING = 4, PAD_PONG = 5 };
struct __attribute__((packed)) PadMsg { uint32_t magic; uint8_t type; uint8_t seq; uint16_t mask; };
// PING e PONG medem o atraso: o relógio manda um número em mask e o controle devolve igual.
// Bits de mask: 0 cima, 1 baixo, 2 esquerda, 3 direita, 4 A, 5 B, 6 X, 7 Y, 8 L, 9 R, 10 Select, 11 Start
