# Relógio Construtor · Tiudiy

Relógio de mesa com a placa **ES3C28P** (ESP32-S3, tela touch de 2,8", microfone e alto-falante). Um pequeno operário monta a hora, barra por barra, a cada minuto. Você pode tocar nele, arrastá-lo, bater palma e mudar a roupa dele. O dia passa na tela: manhã, almoço, tarde e noite, com o clima real da sua cidade.

![Relógio de manhã](docs/img/relogio_manha.png)

## O que ele faz

- **Hora em blocos** que o operário reconstrói a cada minuto, com física e animações.
- **Céu que acompanha o sol**: o fundo escurece aos poucos no entardecer e clareia no amanhecer, no horário real da cidade.
- **Clima de verdade** (Open-Meteo): sol, nuvens, chuva, neblina, vento e previsão. O relógio busca sozinho pelo Wi-Fi a cada 10 minutos.
- **Agenda e lembretes** por calendário ICS, alarmes e avisos com som.
- **Avisos do celular e do computador**: WhatsApp, Teams, e-mail e outros, via ntfy ou pelo app do Mac.
- **Spotify**: música tocando agora, com capa em estilo de vinil, barra de progresso e controles (os controles pedem conta Premium).
- **Painel web** no navegador (`http://relogio.local`) para configurar tudo: Wi-Fi, cidade, tema, roupas, alarmes, Spotify e avisos.
- **Jogo, temas e roupas** para o operário.

| Telas | Temas | Roupas |
|---|---|---|
| ![Telas](docs/img/telas.png) | ![Temas](docs/img/temas.png) | ![Roupas](docs/img/roupas.png) |

| Avisos | Música | Interações |
|---|---|---|
| ![Avisos](docs/img/avisos.png) | ![Música](docs/img/musica.png) | ![Interações](docs/img/interacoes.png) |

Do entardecer à noite, o céu muda aos poucos:

![Pôr do sol](docs/img/por-do-sol.png)

| Manhã | Almoço | Tarde | Noite |
|---|---|---|---|
| ![](docs/img/relogio_manha.png) | ![](docs/img/relogio_almoco.png) | ![](docs/img/relogio_tarde.png) | ![](docs/img/relogio_noite.png) |

Mais de 70 capturas e animações na [galeria](docs/GALERIA.md). Animações dos avisos: [WhatsApp](docs/img/a-whats.gif) · [e-mail](docs/img/a-email.gif) · [lembrete](docs/img/a-lembrete.gif) · [alarme](docs/img/a-alarme.gif) · [página da agenda](docs/img/a-pagina.gif) · [jogo](docs/img/jogo.png)

## Sumário

- [Como funciona](#como-funciona)
- [Telas, mostradores e gestos](#telas-mostradores-e-gestos)
- [O site com o relógio 3D](#o-site-com-o-relógio-3d)
- [Lista de materiais e custo](#lista-de-materiais-e-custo)
- [Pastas](#pastas)
- [Começo rápido](#começo-rápido)
- [Créditos e licença](#créditos-e-licença)

## Como funciona

Tudo roda dentro da placa. O ESP32-S3 desenha cada quadro num buffer na PSRAM e manda para a tela só as linhas que mudaram, por isso a animação fica lisa mesmo num microcontrolador. O mesmo chip mantém o Wi-Fi, busca o clima e a agenda e serve o painel de configuração.

```mermaid
flowchart LR
  subgraph Internet
    OM[Open-Meteo<br>clima e previsão]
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
  MAC[App do Mac<br>Relógio Avisos] -->|/api/notify| NET
  NAV[Navegador<br>relogio.local] <-->|painel web| NET
  OM & ICS & NT & SP --> NET
  NET --> ST --> BLD & SC & PG
  BLD & SC & PG --> TELA
  AU <--> BLD
```

**A cada minuto** o operário compara a hora nova com a da tela, planeja quais barras dos dígitos precisam sair ou entrar, anda até a caixa de peças, carrega cada barra e encaixa no lugar. As barras têm física (caem, quicam e podem ser derrubadas com o dedo).

**Entre um minuto e outro** ele vive a rotina do dia: café e exercício de manhã, marmita no almoço, varre à tarde, toca violão ou lê à noite e dorme às 22h30. O clima muda o que ele faz: na chuva pula nas poças, no calor toma sorvete, no frio usa cachecol, e em dezembro veste a roupa de Papai Noel.

**O céu** segue o horário real do nascer e do pôr do sol da sua cidade, com fase da lua, estrelas, nuvens pela cobertura do Open-Meteo, chuva, neblina, neve e raios.

**O som**: o alto-falante toca alarmes e efeitos. O microfone percebe palmas (ele leva um susto), sopro (venta e o capacete voa) e música (ele dança).

![Reconstrução da hora](docs/midia/reconstrucao.gif)

## Telas, mostradores e gestos

Deslize **para os lados** para trocar de página e **para cima ou para baixo** para trocar de mostrador.

**14 páginas no relógio:** Relógio · Tempo · Detalhes do clima · Foco (pomodoro) · Timer · Cronômetro · Agenda · Mundo (fusos) · Calendário · Respirar · Jogo · Música (Spotify) · Sistema · Ajustes.

![Páginas](docs/midia/grade-paginas.png)

**Mostradores:** Construtor (o operário), Paisagem, Neon, Analógico, Retrô e Palavras. O site tem mais alguns para experimentar (Anéis, Matriz, Órbita, Partículas e Som).

![Mostradores](docs/midia/grade-mostradores.png)

**Temas de cor:**

![Temas](docs/midia/grade-temas.png)

**Interações com o operário:**

| Você faz | Ele faz |
|---|---|
| Toca nele | Acena e solta corações |
| Arrasta e solta | Voa; se cair forte, fica tonto com estrelinhas |
| Toca numa barra | A barra cai; ele resmunga e conserta |
| Toca no céu | Sai um foguete da caixa |
| Toca na caixa | Ela cospe uma peça |
| Bate palma | Leva um susto e pula |
| Sopra no microfone | Venta; com força, o capacete voa e ele corre atrás |
| Canta ou põe música | Dança |
| Grita | Tapa os ouvidos |

| Aceno | Derrubar barra | Vento | Dança |
|---|---|---|---|
| ![](docs/midia/aceno.gif) | ![](docs/midia/derrubar.gif) | ![](docs/midia/vento-capacete.gif) | ![](docs/midia/danca.gif) |

| Chuva | Neve | Tempestade | Noite |
|---|---|---|---|
| ![](docs/midia/chuva.gif) | ![](docs/midia/neve.gif) | ![](docs/midia/tempestade.gif) | ![](docs/midia/noite.gif) |

**Avisos e agenda:** WhatsApp, Teams, e-mail, lembretes e alarmes aparecem com ícone e cor próprios. O modo Não perturbe guarda os avisos sem som e deixa os alarmes tocarem.

| WhatsApp | E-mail | Lembrete | Alarme |
|---|---|---|---|
| ![](docs/img/a-whats.gif) | ![](docs/img/a-email.gif) | ![](docs/img/a-lembrete.gif) | ![](docs/img/a-alarme.gif) |

## O site com o relógio 3D

A pasta [`site/`](site) tem uma página que roda o relógio inteiro no navegador, com a tela, os gestos, o microfone e um modelo 3D da placa numa gaiola de latão. É o mesmo código do firmware, em JavaScript, então dá para testar ideias antes de gravar na placa. Não precisa de build: `npx serve site` e abra `http://localhost:3000`. Para publicar, serve qualquer hospedagem estática (GitHub Pages, Vercel, Netlify).

| Início | Montagem | Dentro da placa | Modelo 3D |
|---|---|---|---|
| ![](docs/midia/site-inicio.png) | ![](docs/midia/site-montar.png) | ![](docs/midia/site-dentro.png) | ![](docs/midia/3d-giro.gif) |

## Lista de materiais e custo

Preços aproximados no Brasil em dezembro de 2026, de lojas on-line e do AliExpress. Variam bastante com frete, impostos e loja.

| Qtd | Peça | Para que serve | Preço aprox. |
|---|---|---|---|
| 1 | Placa **ES3C28P** (ESP32-S3 N16R8, tela IPS 2,8" 320×240, toque capacitivo FT6336G, áudio ES8311 com microfone, LED RGB, carregador de bateria) | É o relógio inteiro: processador, tela, som e Wi-Fi | R$ 40 a R$ 120 |
| 1 | Alto-falante 8 Ω, 1 a 2 W, conector 1,25 mm 2 pinos | Alarmes e efeitos sonoros | R$ 5 a R$ 15 |
| 1 | Cabo USB-C de dados | Gravar o firmware e alimentar | R$ 10 a R$ 20 |
| 1 | Bateria Li-Po 3,7 V, 1000 a 2000 mAh, conector 1,25 mm (opcional) | Funcionar fora da tomada. **Confira a polaridade** | R$ 20 a R$ 40 |
| 1 | LED WS2812 (opcional) | Farol no mastro da gaiola | R$ 2 a R$ 5 |
| ~1 m | Vareta de latão 2 mm (opcional) | Gaiola de suporte | R$ 10 a R$ 25 |
| — | Ferro de solda, estanho, fluxo, alicate (opcional) | Montar a gaiola | (ferramentas) |

**Total:** o básico (placa, alto-falante e cabo) fica entre **R$ 55 e R$ 155**. Com bateria, LED e gaiola, entre **R$ 90 e R$ 225**. Não precisa soldar nada para o relógio funcionar: a placa já vem com tudo, basta encaixar o alto-falante e gravar o firmware.

Pinos da placa e passo a passo da gaiola de latão no [tutorial](docs/TUTORIAL.md#10-o-hardware-peças-e-montagem).

## Pastas

| Pasta | O que tem |
|---|---|
| [`firmware/`](firmware) | Firmware do relógio (PlatformIO, Arduino, LovyanGFX, ArduinoJson). Versão 1.7.2. |
| [`mac-app/`](mac-app) | **Relógio Avisos**, app de barra de menus do macOS que repassa os avisos do WhatsApp e do Teams para o relógio e abre as configurações dele. |
| [`mac-avisos/`](mac-avisos) | Versão antiga em script Python (roda no Terminal), mantida como referência. |
| [`site/`](site) | Site interativo com o relógio no navegador e modelo 3D, sem build. |
| [`docs/`](docs) | [Tutorial completo](docs/TUTORIAL.md) (site, hardware e firmware), [galeria](docs/GALERIA.md) e imagens. |

## Começo rápido

### 1. Gravar o firmware
1. Instale o [PlatformIO](https://platformio.org/) (extensão do VS Code ou `pip install platformio`).
2. Ligue a placa ES3C28P pelo USB-C.
3. Grave:
   ```bash
   cd firmware
   pio run -t upload
   pio device monitor   # opcional: ver o log
   ```
4. Na primeira vez, o relógio cria a rede Wi-Fi **Relogio-Construtor**. Conecte-se a ela e abra `http://192.168.4.1` para escolher a sua rede de casa.

> Para atualizar sem perder as configurações, use apenas `pio run -t upload`. **Não** use `erase_flash`: ele apaga o Wi-Fi, a cidade, os alarmes e a conexão com o Spotify.

### 2. Configurar pelo painel
Abra `http://relogio.local` (ou o IP que aparece na tela de Ajustes do relógio) e escolha a cidade, o tema, os alarmes e o calendário.

### 3. Spotify (opcional)
1. Crie um app em [developer.spotify.com/dashboard](https://developer.spotify.com/dashboard).
2. Em *Redirect URIs*, cadastre `http://127.0.0.1:8888/callback`.
3. No painel do relógio, cartão **Spotify**: cole o Client ID e o Client Secret, clique em **Autorizar**, faça login, copie o endereço da página final (mesmo que ela mostre erro) e cole em **Conectar**.

As chaves ficam guardadas só na memória do relógio, nunca no código.

### 4. Avisos do Mac (opcional)
1. Compile o app: `cd mac-app && zsh build.sh`. Isso gera `build/Relógio Avisos.app` e um zip para compartilhar.
2. Arraste o app para Aplicativos. Na primeira vez, abra com botão direito › Abrir.
3. Em Ajustes do Sistema › Privacidade e Segurança, libere **Acesso Total ao Disco** (para ler os avisos) e **Rede Local** (para falar com o relógio).
4. No ícone da barra de menus, informe o endereço do relógio. Lá você liga e desliga cada app e encontra **Configurações do relógio…** (⌘,).

Para que as permissões continuem valendo depois de recompilar, rode `zsh criar-certificado.sh` uma vez antes do `build.sh`. Ele cria um certificado de assinatura só seu, no seu chaveiro.

### 5. Avisos do celular (opcional)
Instale o app **ntfy**, escolha um tópico e cadastre o mesmo tópico no painel do relógio. Avisos com a tag `whatsapp`, `teams` ou `email` aparecem com o ícone e a cor certos. Também dá para mandar direto:
```bash
curl -X POST http://relogio.local/api/notify -H 'Content-Type: application/json' \
  -d '{"src":"whatsapp","from":"Ana","title":"Ana","msg":"Chego às 8"}'
```

## Créditos e licença

- Inspirado no **Sulphon OS v13**, de Ishaan (licença MIT): o operário, os mostradores e o envio só das linhas que mudaram na tela. Reescrito do zero para a ES3C28P.
- Clima: [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0). Modelo 3D do site: three.js (MIT).
- Licença [MIT](LICENSE) © 2026 Tiudiy.
