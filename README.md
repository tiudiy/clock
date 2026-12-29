# Relógio Construtor · Tiudiy

Um relógio de mesa com tela de toque, feito à mão com fio de cobre, em volta de uma placa **ESP32-S3**. Dentro da tela mora um operário que monta a hora, barra por barra, a cada minuto. O céu, o clima e a roupa dele seguem o dia de verdade na sua cidade.

![O relógio em 3D, girando com a tela ligada](docs/3d/girando.gif)

**[Manual completo](docs/MANUAL.md)** · **[Como foi montado](docs/MONTAGEM.md)** · **[Controle sem fio](docs/CONTROLE.md)** · **[Galeria](docs/GALERIA.md)** · **[Girar o modelo em 3D](docs/3d/relogio.stl)**

## O relógio pronto

| De frente | Por trás | Com a luz acesa |
|---|---|---|
| ![Relógio de frente](docs/fotos/frente.jpg) | ![Relógio por trás](docs/fotos/tras.jpg) | ![Filamento aceso](docs/fotos/luz-acesa.jpg) |

Todas as fotos estão na [montagem](docs/MONTAGEM.md).

## Agora com jogos e controle sem fio

| O controle | Por trás | Um jogo na tela |
|---|---|---|
| ![Controle sem fio](docs/fotos/controle-frente.jpg) | ![ESP32-C3, carregador e bateria](docs/fotos/controle-atras.jpg) | ![Jogo no relógio](docs/telas/jogo-exemplo.png) |

![O controle em 3D, com as peças se separando](docs/3d/controle-desmontando.gif)

O relógio ganhou um emulador de NES, e um controle USB comum virou sem fio com um ESP32-C3. Dá para [trocar a função dos 12 botões](docs/MANUAL.md#trocar-os-botões-do-controle) na tela. Veja [como jogar](docs/MANUAL.md#16-jogos-e-controle-sem-fio) e [como fazer o controle](docs/CONTROLE.md). Jogo da imagem: Zooming Secretary, de Shiru e PinWizz.

## Por dentro

![Peças do relógio](docs/3d/pecas.png)

| Desmontando | Botão e filamento de LED |
|---|---|
| ![O relógio se desmonta e volta](docs/3d/desmontando.gif) | ![O filamento acende](docs/3d/luz.gif) |

O modelo foi desenhado a partir das fotos: a posição das peças é aproximada. A tela nas animações é a imagem do próprio firmware.

## Especificações técnicas

| | |
|---|---|
| **Placa** | ES3C28P, com ESP32-S3 N16R8: dois núcleos de até 240 MHz, 16 MB de flash e 8 MB de PSRAM |
| **Tela** | IPS de 2,8", 320×240, controlador ILI9341V por SPI a 40 MHz |
| **Toque** | Capacitivo, FT6336G por I2C |
| **Som** | Codec ES8311 por I2S, microfone na placa e alto-falante de 8 Ω |
| **Rede** | Wi-Fi de 2,4 GHz, painel no navegador e API HTTP local |
| **Luz** | LED RGB WS2812 da placa e, nesta montagem, um filamento de LED com botão |
| **Bateria** | 3 células de 3,7 V e 1600 mAh em paralelo, cerca de 4800 mAh somados |
| **Carga** | USB-C da placa ou de um módulo TP4056 (HW-373 V1.2.1) |
| **Estrutura** | Fio de cobre dobrado e soldado |
| **Jogos** | Emulador de NES (Nofrendo), 60 quadros por segundo no jogo e 30 imagens por segundo na tela |
| **Controle** | USB comum com ESP32-C3 Super Mini, por ESP-NOW: atraso médio de envio de 1,5 ms |
| **Firmware** | 1.13.0, em C++ com PlatformIO, Arduino, LovyanGFX e ArduinoJson |
| **Avisos do computador** | Programa para Windows 10 e 11 e para macOS 13 ou mais novo |

<details>
<summary><b>Pinos usados</b></summary>

| Função | GPIO |
|---|---|
| Tela SPI: CS / DC / SCK / MOSI / MISO | 10 / 46 / 12 / 11 / 13 |
| Luz de fundo da tela | 45 |
| Toque: SDA / SCL / RST / INT | 16 / 15 / 18 / 17 |
| Áudio I2S: MCLK / BCLK / LRCK / DOUT / DIN | 4 / 5 / 7 / 8 / 6 |
| Liga o amplificador (nível baixo = ligado) | 1 |
| LED RGB | 42 |
| Leitura da bateria | 9 |

</details>

## O que ele faz

![O operário trocando 9:59 por 10:00](docs/telas/anim/reconstrucao.gif)

- **Hora em blocos** que o operário remonta a cada minuto. Dá para tocar nele, arrastar, derrubar barras, bater palma e soprar no microfone.
- **14 telas**: hora, tempo, detalhes do clima, foco, timer, cronômetro, agenda, mundo, calendário, respirar, música, jogos, sistema e ajustes.
- **Clima de verdade**, com a observação do aeroporto mais próximo quando existe e previsão do Open-Meteo.
- **Avisos do computador**: WhatsApp, Teams, Outlook e outros, com o programa **Relógio Avisos** para **Windows e Mac**.
- **Avisos do celular e de e-mail** pelo ntfy.
- **Agenda, lembretes e alarmes**, com leitura do Google Agenda, Outlook e iCloud.
- **Spotify** na tela da hora e na tela Música, com volume (controles pedem conta Premium).
- **Jogos de NES** enviados pelo painel ou em cartão microSD (o cartão ainda não foi testado), com controle sem fio.
- **Abertura TIUDIY CLOCK**, montada pelo operário ao ligar.
- **Bateria** com porcentagem e aviso de carga.
- **Modo simulação** para deixar o relógio de amostra em uma vitrine.
- **Painel no navegador** (`http://relogio.local`) para configurar tudo.

## As telas

![As 14 telas](docs/telas/grade-telas.png)

| Mostradores | Clima e horário |
|---|---|
| ![Mostradores](docs/telas/grade-mostradores.png) | ![Clima](docs/telas/grade-clima.png) |

| Avisos | Roupas |
|---|---|
| ![Avisos](docs/telas/grade-avisos.png) | ![Roupas](docs/telas/grade-roupas.png) |

| Gaveta do Spotify | Um dia inteiro | Chuva | Violão à noite |
|---|---|---|---|
| ![](docs/telas/anim/spotify-gaveta.gif) | ![](docs/telas/anim/dia-inteiro.gif) | ![](docs/telas/anim/chuva.gif) | ![](docs/telas/anim/violao.gif) |

Todas as telas, temas e animações estão na [galeria](docs/GALERIA.md). As imagens saem do próprio código do firmware, com dados de exemplo.

## Peças

**Para o relógio funcionar**

| Qtd | Peça | Preço estimado |
|---|---|---|
| 1 | Placa **ES3C28P** (a ES3N28P não tem toque e não serve) | R$ 40 a R$ 120 |
| 1 | Cabo USB-C de dados | R$ 10 a R$ 20 |
| 1 | Alto-falante 8 Ω, até 1,5 W, conector 1,25 mm de 2 pinos (recomendado) | R$ 5 a R$ 15 |

**Para a montagem das fotos:** 3 células de lítio de 3,7 V, módulo TP4056, chave de alavanca, botão com tampa amarela, filamento de LED e fio de cobre. A lista completa e os cuidados estão na [montagem](docs/MONTAGEM.md).

> **Atenção:** juntar e soldar células de lítio tem risco de curto e fogo. Dá para usar o relógio só no USB, ou com uma bateria pronta, com proteção e conector.

Os preços são estimativas para o Brasil, de dezembro de 2026.

## Começo rápido

1. Baixe o projeto (**Code › Download ZIP**) e ligue a placa no computador pelo USB-C.
2. Grave o firmware com o [PlatformIO](https://platformio.org/):
   ```bash
   pip install platformio
   cd firmware
   pio run -t upload
   ```
3. Toque nos três alvos para calibrar a tela.
4. Aponte a câmera do celular para o QR do relógio e escolha o seu Wi-Fi.
5. Abra `http://relogio.local`, escolha a cidade e pronto.

Travou em algum passo? O [manual](docs/MANUAL.md) explica cada um, com imagens.

## Avisos do computador

| | Windows 10 e 11 | macOS 13 ou mais novo |
|---|---|---|
| Pasta | [`controle-c3/`](controle-c3) | O programa do controle sem fio, para o ESP32-C3 |
| [`jogo-livre/`](jogo-livre) | Zooming Secretary, um jogo gratuito para testar |
| [`windows-app/`](windows-app) | [`mac-app/`](mac-app) |
| Instalar | Dois cliques em `RelogioAvisos.exe`, ou gere o seu com `compilar.bat` | `zsh build.sh` e arraste para Aplicativos |
| Passo a passo | [Manual, parte 7](docs/MANUAL.md#7-avisos-do-computador-windows) | [Manual, parte 8](docs/MANUAL.md#8-avisos-do-computador-mac) |

Os dois leem os avisos no computador e mandam direto para o relógio pela rede de casa. Nada vai para a internet.

## Como funciona

Tudo roda dentro da placa. O ESP32-S3 desenha cada quadro na memória e manda para a tela só as linhas que mudaram. O mesmo chip cuida do Wi-Fi, do clima, da agenda e do painel.

```mermaid
flowchart LR
  subgraph Internet
    OM[Open-Meteo e METAR<br>clima e previsão]
    ICS[Google Agenda<br>link ICS]
    NT[ntfy.sh<br>avisos do celular]
    SP[Spotify<br>música tocando]
  end
  subgraph Relógio["Relógio (ESP32-S3 · ES3C28P)"]
    NET[net.h<br>Wi-Fi, NTP, APIs]
    ST[state.h<br>ajustes na NVS]
    BLD[builder.h<br>o operário e as barras]
    SC[scene.h<br>céu, sol, lua, clima]
    PG[pages.h / faces.h<br>páginas e mostradores]
    AU[audio.h<br>alto-falante e microfone]
    TELA[(Tela 320×240<br>+ toque)]
  end
  PC[Relógio Avisos<br>Windows e Mac] -->|/api/notify| NET
  NAV[Navegador<br>relogio.local] <-->|painel web| NET
  OM & ICS & NT & SP --> NET
  NET --> ST --> BLD & SC & PG
  BLD & SC & PG --> TELA
  AU <--> BLD
```

## Pastas

| Pasta | O que tem |
|---|---|
| [`firmware/`](firmware) | O programa do relógio |
| [`windows-app/`](windows-app) | **Relógio Avisos** para Windows |
| [`mac-app/`](mac-app) | **Relógio Avisos** para Mac |
| [`mac-avisos/`](mac-avisos) | Versão antiga do app do Mac, em Python, guardada como referência |
| [`docs/`](docs) | [Manual](docs/MANUAL.md), [montagem](docs/MONTAGEM.md), [controle sem fio](docs/CONTROLE.md), [código por dentro](docs/CODIGO.md), [galeria](docs/GALERIA.md) e modelo 3D |

## Segurança

O painel do relógio não tem senha. Use só em rede de confiança, não abra o relógio para a internet e não publique o endereço secreto da sua agenda nem o seu tópico do ntfy.

## Créditos e licença

- Inspirado no **Sulphon OS v13**, de Ishaan (licença MIT): o operário, os mostradores e o envio só das linhas que mudaram na tela. Reescrito do zero para a ES3C28P.
- Clima: [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0) e observações METAR de [aviationweather.gov](https://aviationweather.gov/).
- Emulador: **Nofrendo**, de Matthew Conte e outros, na versão do [retro-go](https://github.com/ducalex/retro-go).
- Jogo de exemplo: **Zooming Secretary**, de Shiru e PinWizz (Creative Commons Atribuição).
- Leitura do controle: [ESP32-USB-Soft-Host](https://github.com/tobozo/ESP32-USB-Soft-Host), de tobozo, a partir do trabalho de sdima1357.
- O código do projeto usa a licença [MIT](LICENSE) © 2026 Tiudiy. O emulador e o programa do controle têm licenças próprias: veja [LICENCAS.md](LICENCAS.md).
