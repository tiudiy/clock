# O código por dentro

Para quem quer entender ou mudar o firmware. Para gravar e usar, veja o [manual](MANUAL.md).

É um projeto PlatformIO com o núcleo Arduino e duas bibliotecas: **LovyanGFX** (tela) e **ArduinoJson**. Cada assunto fica em um arquivo de `firmware/src`:

| Arquivo | O que faz |
|---|---|
| `main.cpp` | Liga tudo: toque, páginas, barra de status e o envio para a tela |
| `config.h` | Pinos da placa e valores padrão |
| `gfx.h`, `px.h` | Tela, temas de cor e o desenho em pixel art |
| `builder.h` | O operário: planejador, tarefas, física e brincadeiras |
| `scene.h` | Céu, sol, lua e clima |
| `faces.h`, `pages.h` | Os outros mostradores e as telas internas |
| `net.h`, `panel_html.h` | Wi-Fi, clima, agenda, ntfy, API e o painel |
| `agenda.h` | Compromissos, avisos e alarmes |
| `spotify.h`, `drawer.h`, `volume.h` | Spotify, a gaveta e o controle de volume |
| `audio.h` | Alto-falante, microfone e detecção de palma |
| `battery.h`, `charge.h` | Porcentagem da bateria e aviso de carga |
| `intro.h` | A abertura TIUDIY CLOCK, ao ligar |
| `games.h` | Telas Jogos e Controle, leitura do cartão microSD e o emulador Nofrendo (`firmware/lib/nofrendo`) |
| `pad_rx.h`, `pad_proto.h` | Procura e recebe o controle sem fio por ESP-NOW |
| `tls.h` | Corrige uma falha da conexão segura do Arduino |
| `sim.h` | Modo simulação |
| `state.h` | Ajustes salvos na memória da placa |

## Como a tela é desenhada

Tudo é desenhado em um quadro de 320×240 na memória. A função `pushFrame()` compara cada linha com a do quadro anterior e envia só as diferentes. Um quadro inteiro tem 153.600 bytes e levaria uns 30 ms para sair a 40 MHz. Como quase tudo fica parado, o envio costuma ser bem menor.

## Como o operário pensa

Tudo está em `builder.h`.

**As barras.** Cada dígito tem 7 encaixes, como em um visor de 7 segmentos. São 4 dígitos, então 28 encaixes. Quando o minuto vira, o relógio compara as barras que existem com as que deveriam existir.

**A lista de prioridades.** Sempre que fica livre, ele escolhe a próxima tarefa: levar a barra que está na mão, tirar uma que sobra, buscar uma que falta ou, sem nada para fazer, viver a rotina do dia.

**A rotina.** Depende do horário, do clima e da temperatura: café de manhã, marmita no almoço, violão à noite, guarda-chuva na chuva, sorvete no calor.

**A física.** Pulos, barras derrubadas e o próprio operário, quando você o arremessa, usam a mesma conta: a gravidade muda a velocidade, e a velocidade muda a posição.

## Quer mudar alguma coisa?

- **Tela nova:** crie a função de desenho, some um item em `PAGE_NAMES` e um `case` em `drawPage()`. Para ela aparecer na vitrine, some também uma cena em `sim.h`.
- **Brincadeira nova:** some um item na lista `Idle` e o que ele faz em `builder.h`.
- **Conferência automática:** a cada mudança enviada ao GitHub, o firmware, o controle e o programa de Windows são compilados e o programa de Windows passa por um teste ([`conferir.yml`](../.github/workflows/conferir.yml)).

## Ideias para ir além

- **Comandos de voz** simples com o ESP-SR da Espressif, que roda no ESP32-S3.
- **Cartão microSD** com sons gravados para o alarme.
- **Dois relógios** conversando por ESP-NOW: o operário de um joga uma barra para o outro.

Se fizer o seu, mostre para a comunidade Tiudiy.
