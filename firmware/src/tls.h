// tls.h — conexão segura sem uma falha do core Arduino 2.0.17: depois de stop(), o WiFiClientSecure deixa socket = 0,
// e o próximo stop() (ou o destrutor) fecha o descritor 0, que pode ser um arquivo da memória interna (jogo ou envio).
// Socket de rede nunca é 0 neste chip (começam em 48), então 0 quer dizer "nenhum".
#pragma once
#include <WiFiClientSecure.h>

class TLSClient : public WiFiClientSecure {
  void fix() { if (sslclient && sslclient->socket == 0) sslclient->socket = -1; }
 public:
  void stop() override { fix(); WiFiClientSecure::stop(); fix(); }
  ~TLSClient() { fix(); }
};
