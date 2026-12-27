# Relógio Construtor: como foi feito

Um relógio de mesa com tela touch, microfone e alto-falante. Dentro dele mora um operário que reconstrói a hora a cada minuto, barra por barra. Este guia explica **como o projeto foi feito por dentro**: o site interativo, a gaiola de latão e o código do operário.

> **Só quer montar e usar o relógio?** Vá direto para o [manual](MANUAL.md).

> **Créditos.** A ideia vem do **Sulphon OS v13**, de Ishaan, publicado com licença MIT: o operário "Builder", os mostradores, os temas e o truque de só enviar as linhas que mudaram. Esta versão foi reescrita do zero em JavaScript, ganhou novas interações (toque direto, microfone, som, modelo 3D) e foi pensada para a placa ES3C28P. Se você publicar a sua, mantenha esse crédito.

---

## Sumário

1. [Como o projeto está organizado](#1-como-o-projeto-está-organizado)
2. [Rodando o site no seu computador](#2-rodando-o-site-no-seu-computador)
3. [A tela virtual de 320×240](#3-a-tela-virtual-de-320240)
4. [O operário: cérebro, tarefas e física](#4-o-operário-cérebro-tarefas-e-física)
5. [Toque, gestos e páginas](#5-toque-gestos-e-páginas)
6. [Som e microfone no navegador](#6-som-e-microfone-no-navegador)
7. [O relógio em 3D feito só com código](#7-o-relógio-em-3d-feito-só-com-código)
8. [A página que conta a história na rolagem](#8-a-página-que-conta-a-história-na-rolagem)
9. [Publicando na Vercel](#9-publicando-na-vercel)
10. [O hardware: peças e montagem](#10-o-hardware-peças-e-montagem)
11. [O firmware na ES3C28P](#11-o-firmware-na-es3c28p)
12. [Ideias para ir além](#12-ideias-para-ir-além)

---

## 1. Como o projeto está organizado

Não tem build, não tem framework. São arquivos estáticos que qualquer servidor entrega. Isso facilita muito para ensinar: abriu o arquivo, viu o código.

```
site/
├── index.html          a página, com as 11 seções
├── css/style.css       visual; as cores são variáveis CSS trocadas pelo tema
├── js/
│   ├── main.js         liga tudo: rolagem, botões, microfone, laço de animação
│   ├── os.js           o "sistema" do relógio: tela, barra de status, páginas, gestos
│   ├── builder.js      o mostrador Construtor (o operário)
│   ├── life.js         rotina do dia, roupas, clima e temperatura
│   ├── games.js        os seis jogos da página Jogos
│   ├── faces.js        os outros 9 mostradores
│   ├── audio.js        alto-falante (Web Audio) e microfone (detecção de palma e sopro)
│   ├── stage3d.js      o modelo 3D da placa na gaiola de latão (three.js)
│   ├── sun.js          nascer/pôr do sol e fase da lua
│   ├── util.js         temas, matemática, desenho de 7 segmentos
│   └── vendor/         three.js e dois complementos (MIT), copiados para funcionar offline
└── tools/              página usada para tirar as capturas
```

A regra de ouro do projeto: **o mesmo código que desenha a tela do site é o que vai para o relógio**, só traduzido para C++. Por isso a tela do site tem exatamente o tamanho da tela da placa (320×240) e o operário pensa do mesmo jeito nos dois.

## 2. Rodando o site no seu computador

O navegador não deixa módulos JavaScript (`import`) funcionarem abrindo o arquivo direto com dois cliques. Precisa de um servidorzinho local. Qualquer um destes serve, dentro da pasta do projeto:

```bash
npx serve .
# ou
python3 -m http.server 8080
```

Abra `http://localhost:8080`. O microfone só funciona em `localhost` ou em `https://` (regra dos navegadores).

Dica para aula: abra o console do navegador e brinque com o objeto `os`, que fica exposto de propósito:

```js
os.builder.fireworks(10)        // fogos
os.builder.weather = 'snow'     // neve
os.timeOffset += 60000          // adianta um minuto e veja ele reconstruir
os.setTheme(3)                  // tema Sakura
os.goPage(7)                    // joguinho
```

## 3. A tela virtual de 320×240

Tudo que aparece na "tela" do relógio é desenhado num `<canvas>` que fica na memória (`os.canvas`). Ele tem 640×480 pixels de verdade, mas desenhamos com `ctx.setTransform(2, 0, 0, 2, 0, 0)`, então o código pensa em 320×240. Fica nítido em telas de alta resolução e as coordenadas batem com as da placa.

Esse canvas é usado em dois lugares: vira **textura** da tela do modelo 3D e, se o computador não tiver WebGL, aparece sozinho como imagem 2D.

### O laço de animação

```js
function frame(t) {
  const dt = Math.min(0.05, (t - last) / 1000);  // segundos desde o último quadro
  last = t;
  os.update(dt);       // move tudo e desenha a tela
  stage.update(dt);    // desenha o 3D
  requestAnimationFrame(frame);
}
```

Tudo que se move usa `dt`. Assim a animação tem a mesma velocidade a 30 ou a 144 quadros por segundo. O `Math.min(0.05, …)` evita que tudo "teletransporte" quando você volta de outra aba.

### Só enviar o que mudou

A tela da placa recebe pixels por SPI. Um quadro inteiro de 320×240 em RGB565 tem 153.600 bytes. A 40 MHz isso leva uns 30 ms: não dá 60 fps. O truque do Sulphon é comparar cada linha do quadro novo com a do quadro anterior e só mandar as linhas diferentes.

No site, `os.measure()` faz a mesma conta: calcula um "hash" de cada linha e compara com o anterior. A seção "Só manda o que mudou" mostra em vermelho as linhas que teriam sido enviadas. Quando o operário está parado, quase nada muda.

## 4. O operário: cérebro, tarefas e física

Este é o coração. Está todo em `js/builder.js`.

### As barras

Cada dígito tem 7 encaixes (os segmentos de um display de 7 segmentos). São 4 dígitos, então 28 encaixes. Um array `slots[28]` diz se tem barra ou não em cada um. A tabela `SEG_MASK` diz quais segmentos cada número acende:

```js
// bit0 = topo ... bit6 = meio
export const SEG_MASK = [0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f];
```

Quando o minuto vira, o alvo muda. A função `diffs()` compara o que existe com o que deveria existir e devolve duas listas: barras para **tirar** e encaixes para **preencher**.

### O cérebro (planejador)

A cada vez que o operário fica livre, `plan()` decide a próxima tarefa, nesta ordem de prioridade:

1. Perdeu o capacete? Vai buscar.
2. Está segurando uma barra? Se falta barra em algum lugar, leva até lá. Se não, joga na caixa.
3. Tem barra sobrando num dígito? Vai tirar a mais próxima.
4. Falta barra? Pega uma que esteja caída no chão ou busca na caixa.
5. Nada a fazer? Escolhe algo para passar o tempo: passear, sentar, polir, alongar, soltar pipa, acenar. Com chuva ele abre o guarda-chuva. À noite ele dorme.

Essa ideia de "lista de prioridades" é simples de entender e de estender. Quer que ele faça algo novo? Crie uma tarefa e coloque no lugar certo da lista.

### Tarefas

Cada tarefa é um objeto (`{ kind: 'reach', i: 12, grab: true }`) e `runTask()` avança ela um pouquinho por quadro. Ela devolve `true` quando terminou. A tarefa `reach` (pegar ou encaixar uma barra) tem fases:

- **fase 0:** andar até o encaixe;
- **fase 1:** agachar; se o encaixe for alto, pular;
- **fase 2:** no ar, no topo do pulo (`vy >= 0`) troca a barra;
- **fase 3:** aterrissar e se recompor.

A altura do pulo sai da física: para subir `h` pixels com gravidade `G`, a velocidade inicial é `√(2·G·h)`.

### Física

Pulo, barras derrubadas, barra arremessada para a caixa e o próprio operário quando você arremessa ele usam a mesma receita:

```js
vy += G * dt;   // gravidade
x  += vx * dt;
y  += vy * dt;
if (y > chao) { y = chao; vy = -vy * 0.35; }  // quica e perde energia
```

O arremesso para a caixa é um lançamento oblíquo calculado ao contrário: sabendo onde a barra está, onde a caixa está e quanto tempo queremos que demore (`tf`), calculamos `vx` e `vy`.

### Braços e pernas (IK)

Para a mão ir exatamente até a barra, usamos **cinemática inversa de dois ossos** (`ik()`): dado o ombro e onde a mão deve estar, a lei dos cossenos diz onde fica o cotovelo. A mesma função posiciona os joelhos. É o que faz ele parecer vivo com pouquíssimo código.

### Partículas

Faíscas ao encaixar, poeira ao pisar, corações, notas musicais, confete, fogos e "zzz" são todos o mesmo objeto: posição, velocidade, tempo de vida e tipo. Um único array, um único laço.

### Clima, céu e pássaros

- O **sol** e a **lua** andam num arco entre o nascer e o pôr do sol calculados em `sun.js`. A lua é desenhada com a fase real.
- A **chuva** cai e, para saber onde respingar, `surfaceAt(x)` calcula a superfície mais alta naquela coluna (topo das barras, da caixa ou o chão).
- A **neve** acumula num array `snow[x]` e derrete quando o tempo abre.
- Os **pássaros** pousam no topo dos dígitos e fogem quando o operário chega perto, quando você grita ou quando a barra onde estão some.

### As interações novas

| Você faz | Ele faz |
|---|---|
| Toca nele | Acena e solta corações |
| Arrasta e solta | Voa; se cair forte, fica tonto com estrelinhas |
| Toca numa barra | A barra cai; ele resmunga e conserta |
| Toca no céu | Sai um foguete da caixa |
| Toca na caixa | Ela cospe uma peça |
| Bate palma | Ele leva um susto e pula |
| Sopra no microfone | Venta; com força, o capacete voa e ele corre atrás |
| Canta ou põe música | Ele dança |
| Grita | Ele tapa os ouvidos |

### 4.1 A vida do operário (`js/life.js`)

Quando não há barra para trocar, `builder.plan()` pede uma atividade a `life.pickIdle()`. A ordem de prioridade é:

1. Clima forte: tempestade (se esconder), chuva (pular na poça), neve (boneco de neve).
2. Temperatura: 30 °C ou mais (sorvete, leque), 14 °C ou menos (cachecol e fumacinha).
3. Fim de semana, das 9h às 17h: cadeira de praia.
4. A tabela `ROTINA`, com o horário de cada atividade:

```js
export const ROTINA = [
  { de: 6,    ate: 7.5,  acts: ['coffee', 'exercise'] },
  { de: 11.5, ate: 13.5, acts: ['lunch'] },     // marmita sentado na caixa
  { de: 16,   ate: 18,   acts: ['sweep'] },
  { de: 19.5, ate: 22.5, acts: ['guitar', 'book'] },
  // ...
];
```

Cada atividade é um `case` em `life.runIdle()`. Ela anda até o lugar, define `m.prop` (o objeto que aparece na mão: caneca, marmita, vassoura...) e devolve `true` quando acaba. Para criar uma atividade nova: some uma linha na `ROTINA`, um `case` em `runIdle` e, se precisar, um objeto em `drawProp`.

A cama tem duas tarefas próprias: `bed` (desenrola o colchão, afofa o travesseiro e dorme) às 22h30 e `wakeup` (se espreguiça e dobra a cama) às 6h. Se o minuto vira de madrugada, `m.sleepwalk` liga, ele troca as barras de touca e volta para a cama.

As roupas ficam em `OUTFITS`: cores da camisa e da calça, o chapéu e detalhes como listras, tapa-olho ou barba. `outfitOf()` escolhe a roupa: no modo `'auto'` é Papai Noel em dezembro, caipira em junho e julho e operário no resto do ano.

### 4.2 Os jogos (`js/games.js`)

A página Jogos tem um menu e seis jogos. Cada jogo é um objeto com `init`, `update`, `draw` e as entradas que usa (`down`, `move`, `up`, `clap`). Para criar um sétimo jogo, basta somar um objeto na lista `GAMES`.

`G.voice()` devolve o nível do microfone ou, sem microfone, 0,75 enquanto o dedo está na tela. Assim todo jogo de voz ou de sopro também funciona só com toque. Os recordes ficam no `localStorage` (no firmware, use a NVS do ESP32).

### 4.3 Agenda e avisos (`js/agenda.js` no site, `src/agenda.h` no firmware)

- Compromissos ficam salvos no relógio (localStorage no site, memória NVS na placa). Cada um tem nome, horário, dias, minutos de antecedência e se toca como alarme.
- Google Agenda: cole o "Endereço secreto no formato iCal" no painel. O relógio lê os próximos 7 dias (eventos únicos e repetições diárias/semanais).
- Avisos de fora chegam pelo ntfy.sh: escolha um canal no painel. E-mail: encaminhe para `ntfy-SEUCANAL@ntfy.sh`. WhatsApp: MacroDroid/Tasker/IFTTT no Android mandando para o canal com a etiqueta `whatsapp`. Etiquetas aceitas: email, whatsapp, teams, chat, agenda, alarme. Prioridade 5 fica na tela até alguém tocar.
- Na rede local: `http://relogio.local/notify?title=Oi&msg=Teste&src=chat`.
- Não perturbe guarda os avisos sem som no intervalo escolhido; alarmes continuam tocando.

## 5. Toque, gestos e páginas

`os.pointer(tipo, x, y)` recebe toques em coordenadas da tela (0 a 320, 0 a 240). Ele vem do mouse, do dedo, do clique na tela 3D ou do pad redondo da página. A ordem de decisão:

1. Se o alarme está tocando, qualquer toque desliga.
2. Se a página atual quer o toque (o operário, o joguinho, as partículas), ela recebe primeiro.
3. Se o dedo andou mais de 40 px na horizontal: troca de página. Na vertical: troca de mostrador.
4. Se tocou num botão desenhado na tela: aperta.
5. Senão, conta os toques: 1, 2 ou 3 em menos de 260 ms. Segurou 650 ms: próxima página.

Os botões da tela são registrados a cada quadro com `this.btn(...)`, que desenha e guarda o retângulo. No toque, procuramos o retângulo. É o mesmo jeito que se faz em microcontrolador, sem biblioteca de interface.

Cada página é só uma função de desenho. Para criar uma página nova, adicione um item em `this.PAGES` no `os.js`.

## 6. Som e microfone no navegador

### Alto-falante

`audio.js` usa a **Web Audio API**. Cada som é um oscilador com envelope: começa em zero, sobe rápido e cai exponencialmente. Ruído filtrado faz passos, explosões e trovão. Não tem nenhum arquivo de áudio: tudo é sintetizado, igual será no relógio.

O alarme chama `alarmBeep(nivel)`, que fica mais alto e mais agudo conforme o tempo passa.

### Microfone

```js
const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
const analyser = ctx.createAnalyser();
ctx.createMediaStreamSource(stream).connect(analyser);
```

O analisador não é ligado nos alto-falantes (senão daria microfonia). A cada quadro lemos duas coisas:

- **Volume (RMS):** raiz da média dos quadrados das amostras. Vira `audio.level` de 0 a 1.
- **Espectro (FFT):** quanto de energia tem em cada frequência.

Com isso detectamos:

- **Palma:** pico muito alto e curto (`pico > 0.6`), com intervalo mínimo de 180 ms. Duas palmas em 0,7 s contam como "duas palmas".
- **Sopro:** muita energia abaixo de 500 Hz por mais de 0,25 s. Sopro é ruído grave e contínuo.
- **Grito:** volume acima de 0,8.

Os limites estão no começo de `updateMic()`. Cada microfone é diferente: ajuste com seus alunos, é um ótimo exercício.

O áudio nunca sai do navegador. Diga isso na página do seu site também.

## 7. O relógio em 3D feito só com código

Em vez de modelar no Blender, o relógio é montado com formas simples do **three.js** em `stage3d.js`: caixas para a placa e a tela, cilindros para as varetas de latão, alto-falante e mastro, esferas para as soldas e o LED.

Três truques fazem a diferença:

1. **A tela é viva.** `new THREE.CanvasTexture(os.canvas)` e, a cada quadro, `tex.needsUpdate = true`. Tudo que o operário faz aparece no modelo.
2. **Dá para tocar na tela 3D.** Um `Raycaster` acha onde o mouse bate na malha da tela. O ponto vem com coordenada `uv` (0 a 1), que multiplicamos por 320×240 e mandamos para `os.pointer`. Arrastar o operário funciona até com o modelo girado.
3. **Latão de verdade.** `RoomEnvironment` gera um ambiente para reflexos. Com `metalness: 1` e `roughness: 0.28`, o dourado fica convincente sem nenhuma imagem.

Para a vista explodida, cada peça é um grupo com um vetor de deslocamento. `explode` vai de 0 a 1 suavemente e a posição é `deslocamento × explode`. As etiquetas são `<span>` HTML posicionados projetando o centro de cada peça na tela com `vector.project(camera)`.

O farol RGB pulsa e tem uma `PointLight` de verdade, que pinta a gaiola com a cor do tema.

## 8. A página que conta a história na rolagem

Cada `<section class="scene">` tem atributos que dizem o que o relógio faz quando ela está no meio da tela:

```html
<section id="dentro" data-view='{"rotY":-0.85,"rotX":0.3,"dist":29}' data-explode="1">
```

- `data-view`: para onde a câmera vai;
- `data-explode`: desmontar o relógio;
- `data-stats`: medir as linhas alteradas;
- `data-time="alarm"`: a rolagem controla a hora de 06:57 a 07:00 e o brilho da tela.

A função `onScroll()` acha a seção ativa e `enter()` aplica o estado. A câmera não pula: ela se aproxima do alvo com `damp()`, uma interpolação que não depende da taxa de quadros.

Animações de entrada usam `IntersectionObserver` e transições CSS. Os títulos são quebrados em palavras, cada uma com um atraso (`--i`). Quem prefere menos movimento (`prefers-reduced-motion`) recebe a página sem animação.

O tema troca **variáveis CSS** (`--pri`, `--acc`, …) na raiz. Todo o CSS usa essas variáveis, e `color-mix()` cria as transparências. Por isso a página inteira muda de cor junto com o relógio.

## 9. Publicando na Vercel

1. Crie uma conta em vercel.com.
2. Suba a pasta `site` para um repositório no GitHub (ou use `npx vercel` dentro da pasta).
3. Na Vercel: **Add New → Project**, escolha o repositório. Framework: **Other**. Sem comando de build. Diretório de saída: a raiz.
4. Deploy. Em um minuto você tem um endereço `https://…vercel.app`.

Também funciona no Netlify, GitHub Pages ou em qualquer hospedagem que sirva arquivos estáticos. Para colocar dentro do site do Tiudiy, copie a pasta para um caminho como `/relogio/` e os caminhos relativos continuam funcionando.

## 10. O hardware: peças e montagem

### Peças

A lista para comprar, com preços e cuidados, está no [manual](MANUAL.md#1-o-que-comprar). Para a gaiola:

| Qtd | Peça | Observação |
|---|---|---|
| 1 | Placa **ES3C28P** (ESP32-S3 N16R8, tela IPS 2,8" 240×320, touch capacitivo) | já tem codec de áudio ES8311, amplificador, microfone, LED RGB, carregador de bateria e leitor de cartão |
| 1 | Alto-falante 8 Ω, até 1,5 W, conector 1,25 mm 2 pinos | vai no conector *speaker* |
| 1 | Bateria Li-Po 3,7 V, 1000 a 2000 mAh, conector 1,25 mm 2 pinos | **confira a polaridade**: conectores de bateria não têm padrão |
| 1 | Cabo USB-C de dados | |
| 1 | LED WS2812 (opcional) | para o farol no mastro |
| ~1 m | Vareta de latão 2 mm | |
| — | Ferro de solda, estanho, fluxo, alicate de corte, lixa fina | |

### Pinos da ES3C28P

| Função | GPIO |
|---|---|
| Tela SPI: CS / DC / SCK / MOSI / MISO | 10 / 46 / 12 / 11 / 13 |
| Luz de fundo | 45 |
| Toque FT6336G: SDA / SCL / RST / INT | 16 / 15 / 18 / 17 |
| Áudio I2S: MCLK / BCLK / LRCK / DOUT / DIN | 4 / 5 / 7 / 8 / 6 |
| Liga o amplificador (nível **baixo** = ligado) | 1 |
| LED RGB WS2812 | 42 |
| Bateria (ADC) | 9 |
| Livres no conector de expansão | 2, 3, 14, 21 |

Fonte: página e manual da ES3C28P no LCDwiki (lcdwiki.com/2.8inch_ESP32-S3_Display). Revisões diferentes podem mudar algo: confira na sua.

### Montando a gaiola

1. Corte 4 varetas do comprimento da placa + 2 cm, 4 da altura + 2 cm e 4 da profundidade (uns 4 cm).
2. Solde primeiro dois retângulos (frente e trás). Uma tábua com pregos nos cantos vira um gabarito perfeito.
3. Una os dois retângulos com as 4 varetas de profundidade.
4. Solde 4 "presilhas" curtas na frente que encostam nos furos de fixação da placa. Ou prenda com parafusos M3 e espaçadores.
5. Prenda a bateria e o alto-falante atrás com fita dupla face.
6. Opcional: um mastro de vareta num canto de trás com o WS2812 na ponta. Três fios finos até o conector de expansão (5V/3V3, GND e IO21, por exemplo).

> Solde a gaiola **antes** de colocar a placa. Latão esquenta muito e espalha calor.

## 11. O firmware na ES3C28P

O firmware está pronto na pasta [`firmware/`](../firmware). Para gravar, siga o [manual, parte 3](MANUAL.md#3-gravar-o-programa-no-relógio).

É um projeto PlatformIO com o núcleo Arduino e duas bibliotecas: **LovyanGFX** (tela) e **ArduinoJson**. O operário do site foi traduzido de JavaScript para C++ quase linha a linha. Cada assunto fica em um arquivo de `firmware/src`:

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
| `sim.h` | Modo simulação |
| `state.h` | Ajustes salvos na memória da placa |

**O quadro na PSRAM.** Tudo é desenhado em um quadro de 320×240 na memória. A função `pushFrame()` compara cada linha com a do quadro anterior e envia só as diferentes.

**Tela nova?** Crie a função de desenho, some um item em `PAGE_NAMES` e um `case` em `drawPage()`. Para ela aparecer na vitrine, some também uma cena em `sim.h`.

**Conferência automática.** A cada mudança enviada ao GitHub, o firmware e o programa de Windows são compilados e o programa de Windows passa por um teste ([`conferir.yml`](../.github/workflows/conferir.yml)).

## 12. Ideias para ir além

- **Comandos de voz** simples ("acorda", "fogos") com o ESP-SR da Espressif, que roda no ESP32-S3.
- **Cartão microSD** com sons gravados e músicas para o alarme.
- **Dois relógios** conversando por ESP-NOW: o operário de um "joga" uma barra para o outro.
- **Modo aula:** uma página mostrando, ao vivo, o estado do cérebro do operário (tarefa atual e listas de barras).

Bom projeto! Se fizer o seu, mostre para a comunidade Tiudiy.
