# Relógio Construtor · Tiudiy

Relógio de mesa feito com a placa **ES3C28P** (ESP32-S3 com tela touch de 2,8", microfone e alto-falante). Um pequeno operário monta a hora, barra por barra, a cada minuto. O céu, o clima e a roupa dele seguem o dia de verdade na sua cidade.

![O operário trocando 9:59 por 10:00](docs/telas/anim/reconstrucao.gif)

**Quer montar o seu? Siga o [manual completo](docs/MANUAL.md)**: peças, ligação, gravação, Wi-Fi, avisos do computador e do celular, Spotify e uso. Não precisa soldar nem saber programar.

Versão atual do firmware: **1.9.2**.

## O que ele faz

- **Hora em blocos** que o operário remonta a cada minuto. Dá para tocar nele, arrastar, derrubar barras, bater palma e soprar no microfone.
- **13 telas**: hora, tempo, detalhes do clima, foco, timer, cronômetro, agenda, mundo, calendário, respirar, música, sistema e ajustes.
- **Clima de verdade**, com a observação do aeroporto mais próximo quando existe e previsão do Open-Meteo.
- **Avisos do computador**: WhatsApp, Teams, Outlook e outros, com o programa **Relógio Avisos** para **Windows e Mac**.
- **Avisos do celular e de e-mail** pelo ntfy.
- **Agenda, lembretes e alarmes**, com leitura do Google Agenda, Outlook e iCloud.
- **Spotify** na tela da hora e na tela Música, com volume (controles pedem conta Premium).
- **Bateria** com porcentagem e aviso de carga.
- **Modo simulação** para deixar o relógio de amostra em uma vitrine.
- **Painel no navegador** (`http://relogio.local`) para configurar tudo.

## As telas

![As 13 telas](docs/telas/grade-telas.png)

| Mostradores | Clima e horário |
|---|---|
| ![Mostradores](docs/telas/grade-mostradores.png) | ![Clima](docs/telas/grade-clima.png) |

| Avisos | Roupas |
|---|---|
| ![Avisos](docs/telas/grade-avisos.png) | ![Roupas](docs/telas/grade-roupas.png) |

| Gaveta do Spotify | Um dia inteiro | Chuva | Violão à noite |
|---|---|---|---|
| ![](docs/telas/anim/spotify-gaveta.gif) | ![](docs/telas/anim/dia-inteiro.gif) | ![](docs/telas/anim/chuva.gif) | ![](docs/telas/anim/violao.gif) |

Todas as telas, temas e animações estão na [galeria](docs/GALERIA.md). As imagens saem do próprio código do firmware 1.9.2, com dados de exemplo.

## Peças

| Qtd | Peça | Preço estimado |
|---|---|---|
| 1 | Placa **ES3C28P** (a ES3N28P não tem toque e não serve) | R$ 40 a R$ 120 |
| 1 | Cabo USB-C de dados | R$ 10 a R$ 20 |
| 1 | Alto-falante 8 Ω, até 1,5 W, conector 1,25 mm de 2 pinos (recomendado) | R$ 5 a R$ 15 |
| 1 | Bateria de lítio 3,7 V, conector 1,25 mm de 2 pinos (opcional, **confira a polaridade**) | R$ 20 a R$ 40 |

Estimativas para o Brasil, em dezembro de 2026. Detalhes e cuidados com a bateria no [manual](docs/MANUAL.md#1-o-que-comprar).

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
| Pasta | [`windows-app/`](windows-app) | [`mac-app/`](mac-app) |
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
| [`firmware/`](firmware) | O programa do relógio (PlatformIO, Arduino, LovyanGFX, ArduinoJson) |
| [`windows-app/`](windows-app) | **Relógio Avisos** para Windows |
| [`mac-app/`](mac-app) | **Relógio Avisos** para Mac |
| [`mac-avisos/`](mac-avisos) | Versão antiga do app do Mac, em Python, guardada como referência |
| [`site/`](site) | Site com o relógio interativo e o modelo 3D. Tem jogos e mostradores que não existem no relógio |
| [`docs/`](docs) | [Manual](docs/MANUAL.md), [tutorial de como foi feito](docs/TUTORIAL.md) e [galeria](docs/GALERIA.md) |

Para ver o site no computador: `npx serve site` e abra `http://localhost:3000`.

## Segurança

O painel do relógio não tem senha. Use só em rede de confiança, não abra o relógio para a internet e não publique o endereço secreto da sua agenda nem o seu tópico do ntfy.

## Créditos e licença

- Inspirado no **Sulphon OS v13**, de Ishaan (licença MIT): o operário, os mostradores e o envio só das linhas que mudaram na tela. Reescrito do zero para a ES3C28P.
- Clima: [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0) e observações METAR de [aviationweather.gov](https://aviationweather.gov/). Modelo 3D do site: three.js (MIT).
- Licença [MIT](LICENSE) © 2026 Tiudiy.
