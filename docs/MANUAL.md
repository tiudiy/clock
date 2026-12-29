# Manual do Relógio Construtor

Do zero até o relógio funcionando: o que comprar, como ligar, como gravar, como configurar e como usar. Não precisa saber programar.

Vale para o firmware **1.13.0**. A versão do seu aparece na tela **Ajustes** do relógio, no canto de cima.

![Todas as telas](telas/grade-telas.png)

## Sumário

1. [O que comprar](#1-o-que-comprar)
2. [Como ligar as peças](#2-como-ligar-as-peças)
3. [Gravar o programa no relógio](#3-gravar-o-programa-no-relógio)
4. [Primeira vez: toque e Wi-Fi](#4-primeira-vez-toque-e-wi-fi)
5. [O painel de configuração](#5-o-painel-de-configuração)
6. [Agenda, lembretes e alarmes](#6-agenda-lembretes-e-alarmes)
7. [Avisos do computador: Windows](#7-avisos-do-computador-windows)
8. [Avisos do computador: Mac](#8-avisos-do-computador-mac)
9. [Avisos do celular](#9-avisos-do-celular)
10. [Spotify](#10-spotify)
11. [Como usar o relógio](#11-como-usar-o-relógio)
12. [Modo simulação, para vitrine](#12-modo-simulação-para-vitrine)
13. [Atualizar sem perder os ajustes](#13-atualizar-sem-perder-os-ajustes)
14. [Problemas comuns](#14-problemas-comuns)
15. [Para quem programa: a API do relógio](#15-para-quem-programa-a-api-do-relógio)
16. [Jogos e controle sem fio](#16-jogos-e-controle-sem-fio)

---

## 1. O que comprar

**O mínimo para funcionar**

| Qtd | Peça | O que conferir na compra | Preço estimado |
|---|---|---|---|
| 1 | Placa **ES3C28P** (2.8inch ESP32-S3 Display) | Tem que ser **ES3C28P**, com toque. A **ES3N28P** é parecida, mas não tem toque e não serve | R$ 40 a R$ 120 |
| 1 | Cabo **USB-C de dados** | Alguns cabos só carregam. Precisa ser de dados | R$ 10 a R$ 20 |

A placa já traz o processador (ESP32-S3 com 16 MB de memória e 8 MB de PSRAM), a tela de 2,8" e 320×240, o toque, o microfone, o chip de som, o Wi-Fi e o carregador de bateria.

**Recomendado**

| Qtd | Peça | O que conferir na compra | Preço estimado |
|---|---|---|---|
| 1 | Alto-falante pequeno, 8 Ω, até 1,5 W, com conector **1,25 mm de 2 pinos** | Sem ele o relógio funciona, mas mudo: alarmes só aparecem na tela | R$ 5 a R$ 15 |

**Opcional, para usar fora da tomada**

| Qtd | Peça | O que conferir na compra | Preço estimado |
|---|---|---|---|
| 1 | Bateria de lítio de **3,7 V**, 1 célula, com circuito de proteção e conector **1,25 mm de 2 pinos** | A **polaridade** do conector, veja o passo 2 | R$ 20 a R$ 40 |

**Opcional, para montar como o das fotos:** fio de cobre, chave, botão e filamento de LED. A lista e o passo a passo estão em [Como foi montado](MONTAGEM.md).

> Os preços são estimativas para o Brasil, de dezembro de 2026. Mudam muito com loja, frete e imposto.

**O relógio original**

| Frente | Por trás |
|---|---|
| ![Frente](fotos/frente.jpg) | ![Por trás](fotos/tras.jpg) |

Ele usa a placa ES3C28P e três células de 3,7 V e 1600 mAh em paralelo (cerca de 4800 mAh somados), com um módulo de carga TP4056 que tem o próprio USB-C. Você não precisa copiar isso: uma bateria pronta, com proteção, já resolve. Leia os [cuidados com as células](MONTAGEM.md#antes-de-copiar-cuidado-com-as-células) antes.

Dados da placa: [LCDwiki, 2.8inch ESP32-S3 Display](https://www.lcdwiki.com/2.8inch_ESP32-S3_Display).

## 2. Como ligar as peças

Não precisa soldar nada. Faça tudo com o **cabo USB desconectado**.

1. **Alto-falante:** encaixe no conector de 2 pinos marcado para alto-falante (*speaker*, JP3). A posição dos fios não importa.
2. **Bateria (se tiver):** encaixe no conector de 2 pinos da bateria (JP1). **Antes, confira a polaridade**: compare o fio vermelho da bateria com o sinal **+** da placa. As fábricas não seguem um padrão, e bateria invertida pode queimar a placa. Na dúvida, meça com um multímetro.
3. **USB-C:** é por ele que a placa liga, recebe o programa e carrega a bateria.

**Cuidados com bateria de lítio**

- Use só bateria de 1 célula (3,7 V). Nunca ligue duas em série nesta placa.
- Não use bateria estufada, amassada ou furada, e não deixe carregando sobre algo que pegue fogo.
- **Várias em paralelo:** só junte baterias do mesmo modelo, com a mesma idade e a **mesma tensão** no momento de ligar, cada uma com proteção. Se uma estiver mais cheia que a outra, passa uma corrente alta entre elas. Se você não tem prática, use uma bateria só, maior.
- **Carregador externo:** se usar uma plaquinha de carga separada, ligue **um USB de cada vez**, o da placa ou o do carregador, nunca os dois juntos.

## 3. Gravar o programa no relógio

Você precisa fazer isso uma vez. Leva uns 10 minutos, a maior parte baixando ferramentas.

### Baixe o projeto

Na página do projeto no GitHub, clique em **Code › Download ZIP** e descompacte. Quem usa Git pode fazer `git clone https://github.com/tiudiy/clock`.

### Jeito 1: pelo VS Code (Windows, Mac e Linux)

1. Instale o [Visual Studio Code](https://code.visualstudio.com/).
2. No VS Code, abra **Extensões**, procure **PlatformIO IDE** e instale. Espere terminar e reinicie o VS Code se ele pedir.
3. **Arquivo › Abrir pasta** e escolha a pasta **`firmware`** do projeto (ela, e não a pasta de cima).
4. Ligue o relógio no computador com o cabo USB-C.
5. Na barra de baixo, clique na seta **→ (Upload)**. Na primeira vez ele baixa as ferramentas sozinho.
6. Quando aparecer **SUCCESS**, está gravado. O relógio reinicia e mostra a calibração do toque.

### Jeito 2: pelo terminal

Precisa do [Python 3](https://www.python.org/downloads/). No Windows, marque **Add Python to PATH** ao instalar.

```bash
pip install platformio
cd firmware
pio run -t upload
```

Se o Windows disser que não conhece `pio`, use `python -m platformio run -t upload`.

### Se não gravar

- **Não achou a porta:** troque o cabo (precisa ser de dados), tente outra entrada USB e feche programas que usem a porta serial.
- **Fica em "Connecting…":** segure o botão **BOOT** da placa, aperte e solte o **RESET**, solte o BOOT e grave de novo. No fim, aperte RESET.
- **Linux, erro de permissão:** `sudo usermod -aG dialout $USER`, saia da sessão e entre de novo.

## 4. Primeira vez: toque e Wi-Fi

### Calibrar o toque

Ao ligar, o operário monta o nome **TIUDIY CLOCK** em 5 segundos. Depois da primeira vez, um toque na tela pula a abertura.

![Abertura](telas/anim/abertura.gif)

Na primeira vez aparecem três alvos, um de cada vez. Toque no centro de cada um. Isso só acontece uma vez.

Para refazer: segure o botão **BOOT** por 1 segundo com o relógio ligado, ou use **Avançado › Calibrar o toque na tela** no painel.

### Ligar no Wi-Fi

| 1. O relógio mostra o QR | 2. O painel abre no celular |
|---|---|
| ![QR do Wi-Fi](telas/wifi-qr.png) | ![Escolha da rede](telas/painel-wifi.png) |

1. Aponte a câmera do celular para o QR. Ele entra na rede **Relogio-Construtor**, que não tem senha.
2. O painel costuma abrir sozinho. Se não abrir, deslize a tela do relógio para o lado, aponte para o segundo QR ou digite `http://192.168.4.1` no navegador.
3. Escolha a sua rede, digite a senha e toque em **Conectar**.
4. O relógio reinicia. Volte o celular para o seu Wi-Fi.

O relógio só enxerga redes de **2,4 GHz**. Se a sua rede não aparece na lista, ela pode ser só de 5 GHz.

> Se o celular avisar que a rede "não tem internet", escolha continuar conectado. É normal: ela só serve para configurar.

**Sem celular:** no Mac, com o cabo USB, dê dois cliques em `firmware/tools/relogio-wifi.command`. Em qualquer sistema, abra o monitor serial (`pio device monitor`) e envie `WIFI`, um espaço, o nome da rede, um **TAB** e a senha.

## 5. O painel de configuração

Com o celular ou o computador **no mesmo Wi-Fi** do relógio, abra:

### `http://relogio.local`

Se não abrir, use o número que aparece na tela **Ajustes** do relógio (por exemplo `http://192.168.0.50`), ou aponte a câmera para o QR dessa tela.

### Comece pela cidade

Em **Aparência**, digite a sua cidade em **Buscar cidade**, toque em **Buscar** e escolha na lista. Isso acerta o clima, o nascer e o pôr do sol.

O relógio usa o **horário de Brasília**. Quem mora em outro fuso pode mudar pela [API](#15-para-quem-programa-a-api-do-relógio), no campo `tz`.

![Aparência](telas/painel-aparencia.png)

| Opção | O que muda |
|---|---|
| Mostrador | O desenho da hora: Construtor, Grande, Neon, Analógico, Retrô ou Palavras |
| Tema dos outros mostradores | As cores de todos, menos o Construtor |
| Roupa do bonequinho | Automática (segue o tempo e o horário) ou uma fixa |
| Cor das telas internas | As cores das outras 13 telas |
| Cor dos segmentos apagados | A parte do número que não está acesa, de dia e de noite |
| Formato, brilho e volume | 12 ou 24 horas, luz da tela e som |
| Recado na tela | Ainda **não aparece** no relógio na versão 1.13.0, mesmo salvando |

Toque em **Salvar** no fim.

### Não perturbe e ajustes avançados

![Não perturbe e avançado](telas/painel-avancado.png)

No **Não perturbe**, os avisos chegam sem som no horário escolhido. Alarmes tocam assim mesmo.

O **Avançado** corrige toque espelhado e cores trocadas, e tem botões para testar climas e brincadeiras.

> **Segurança:** o painel não tem senha. Qualquer pessoa no seu Wi-Fi consegue abrir, mudar ajustes e ver o endereço da agenda e o tópico de avisos. Use só em rede de confiança e não abra o relógio para a internet no roteador.

## 6. Agenda, lembretes e alarmes

![Agenda no painel](telas/painel-agenda.png)

**No próprio relógio:** no cartão **Agenda do relógio**, escreva o que é, a hora, quanto tempo antes avisar, a repetição e se é **lembrete** (aparece na tela) ou **alarme** (toca). Toque em **Adicionar**.

**Google Agenda**

1. No computador, abra o Google Agenda e vá em **Configurações**.
2. À esquerda, clique na sua agenda e procure **Integrar agenda**.
3. Copie o **Endereço secreto no formato iCal**.
4. No painel do relógio, cole em **Integrações › Calendário** e toque em **Salvar**.

Outlook e iCloud também funcionam: publique o calendário e use o link `.ics`. O relógio lê os próximos 7 dias.

> Esse endereço é secreto: quem tiver o link lê a sua agenda. Não publique nem mostre em vídeo.

![Alarme](telas/alarme.png)

Para parar um alarme, **toque na tela** ou **bata palma**.

## 7. Avisos do computador: Windows

O programa **Relógio Avisos** fica perto do relógio do Windows e repassa para o seu relógio os avisos de WhatsApp, Teams, Outlook e outros. Funciona no Windows 10 e 11.

![Menu do programa no Windows](telas/windows-menu.png)

(A aparência das letras pode variar no seu Windows.)

### Instalar

1. Na pasta `windows-app`, dê dois cliques em **`RelogioAvisos.exe`**. Não tem instalador; se quiser, mova antes o arquivo para uma pasta fixa.
2. O Windows pode mostrar **"O Windows protegeu o computador"**, porque o programa não tem assinatura paga. Clique em **Mais informações › Executar assim mesmo**. Se preferir não confiar no arquivo pronto, dê dois cliques em **`compilar.bat`**: ele gera o seu a partir do código, com o compilador que já vem no Windows, na pasta `pronto`.
3. Se o Windows perguntar se o programa pode acessar as notificações, responda **Sim**.
4. Procure o **ícone amarelo** perto do relógio do Windows. Ele pode estar escondido na setinha **^**.
5. Clique com o botão direito e escolha **Enviar aviso de teste**. O aviso tem que aparecer no relógio.
6. Marque **Abrir junto com o Windows**.

### O menu

| Item | Para que serve |
|---|---|
| Repassar avisos | Liga e pausa tudo |
| Apps | Escolhe quais apps vão para o relógio. WhatsApp e Teams já vêm ligados. Outros apps entram na lista depois do primeiro aviso deles |
| Mostrar o texto da mensagem | Desligado, aparece só quem mandou |
| Ler os avisos por | De onde o programa lê. Deixe no **Automático** |
| Configurações do relógio… | Abre o painel |
| Endereço do relógio… | Troque pelo IP se `relogio.local` não funcionar |
| Diagnóstico… | Gera um texto que mostra o que está funcionando, sem o conteúdo dos avisos |

### Se não chegar aviso

- **O aviso aparece no Windows?** O programa só repassa o que o Windows mostra. Ligue as notificações do app em **Configurações › Sistema › Notificações**. Se a janela do WhatsApp estiver aberta na sua frente, ele pode não gerar aviso.
- **"Falta permissão para ler os avisos":** clique em **Liberar a leitura de avisos no Windows…** e ligue o acesso. Se o Relógio Avisos não estiver na lista, escolha **Ler os avisos por › Arquivo de notificações**. Nesse modo ele lê, sem alterar, o arquivo em que o Windows guarda os seus avisos.
- **WhatsApp ou Teams no navegador:** o aviso vem em nome do navegador. Espere o primeiro chegar e ligue o navegador em **Apps › Outros que já avisaram**. Assim vão todos os avisos dele.
- **"Relógio fora do ar":** veja [Problemas comuns](#14-problemas-comuns).

O programa lê os avisos no seu computador e manda direto para o relógio, pela rede de casa. Nada vai para a internet.

## 8. Avisos do computador: Mac

O app **Relógio Avisos** do Mac fica na barra de menus e faz a mesma coisa. Precisa do macOS 13 ou mais novo.

1. Abra o Terminal e instale as ferramentas da Apple, se ainda não tiver: `xcode-select --install`.
2. Gere o app:
   ```bash
   cd mac-app
   zsh criar-certificado.sh   # opcional, só uma vez: mantém as permissões quando você gerar de novo
   zsh build.sh
   ```
3. Arraste `build/Relógio Avisos.app` para **Aplicativos** e abra com o botão direito **› Abrir**.
4. Em **Ajustes do Sistema › Privacidade e Segurança**, ligue o Relógio Avisos em **Acesso Total ao Disco** (para ler os avisos) e em **Rede Local** (para falar com o relógio).
5. Saia do app pelo menu e abra de novo. Use **Enviar aviso de teste** e marque **Abrir ao iniciar sessão**.

O menu tem as mesmas opções do Windows: apps, texto da mensagem, endereço e configurações do relógio.

## 9. Avisos do celular

Usa o [ntfy](https://ntfy.sh), um serviço gratuito de avisos.

1. No painel, em **Integrações**, invente um **tópico** longo e difícil de adivinhar, como `relogio-casa-k39x7q2`, e toque em **Salvar**.
2. Teste pelo computador: `curl -d "Olá, relógio" ntfy.sh/SEU-TOPICO`

> O tópico funciona como senha: quem souber o nome consegue ler e mandar avisos.

- **Android:** com um app de automação, como o MacroDroid ou o Tasker, crie uma regra: quando chegar notificação do WhatsApp, faça um POST para `https://ntfy.sh/SEU-TOPICO`, com o texto no corpo e o cabeçalho `Tags: whatsapp`.
- **iPhone:** o iOS não deixa um app ler as notificações de outro. Use o programa do Windows ou do Mac.
- **E-mail:** encaminhe para `ntfy-SEU-TOPICO@ntfy.sh`.

A etiqueta (`Tags`) escolhe o ícone: `whatsapp`, `teams`, `email`, `chat`, `agenda` ou `alarme`. Com `Priority: 5`, o aviso fica na tela até alguém tocar.

![Integrações](telas/painel-integracoes.png)

## 10. Spotify

Mostra a música que está tocando em qualquer aparelho seu e controla a reprodução. Precisa de conta **Premium**. O som continua saindo de onde você já ouve, não do relógio.

1. Entre em [developer.spotify.com/dashboard](https://developer.spotify.com/dashboard) com a sua conta e clique em **Create app**.
2. Dê um nome qualquer. Em **Redirect URI**, coloque exatamente `http://127.0.0.1:8888/callback`. Marque **Web API** e salve.
3. Nas configurações do app, copie o **Client ID** e o **Client Secret**.
4. No painel do relógio, cartão **Spotify**, cole os dois e toque em **Salvar**.
5. Toque em **Autorizar no Spotify** e aceite. O navegador vai para uma página que **dá erro**. É esperado.
6. Copie o **endereço inteiro** dessa página (começa com `http://127.0.0.1:8888/callback?code=`), cole em **Endereço depois de autorizar** e toque em **Conectar**.

![Spotify no painel](telas/painel-spotify.png)

As chaves ficam guardadas só no relógio.

## 11. Como usar o relógio

### Gestos

| Gesto | O que faz |
|---|---|
| Deslizar para os lados | Troca de tela |
| Deslizar para cima ou para baixo, na tela da hora | Troca de mostrador |
| Tocar num aviso | Fecha o aviso |
| Tocar na tela ou bater palma com o alarme tocando | Para o alarme |

### As 14 telas

| | | |
|---|---|---|
| ![](telas/tela-relogio.png)<br>**Relógio.** Hora, clima, próximo alarme, bateria e Wi-Fi | ![](telas/tela-tempo.png)<br>**Tempo.** Agora, sol e os próximos 4 dias | ![](telas/tela-detalhes.png)<br>**Detalhes.** Próximas horas, vento, UV, umidade e chuva |
| ![](telas/tela-foco.png)<br>**Foco.** Blocos de 25 minutos, com pausas de 5 | ![](telas/tela-timer.png)<br>**Timer.** Some 1 ou 5 minutos e inicie | ![](telas/tela-cronometro.png)<br>**Cronômetro.** Com as últimas voltas |
| ![](telas/tela-agenda.png)<br>**Agenda.** Próximo compromisso, o dia e os últimos avisos | ![](telas/tela-mundo.png)<br>**Mundo.** Lisboa, Nova York e Tóquio | ![](telas/tela-calendario.png)<br>**Calendário.** As setas mudam o mês |
| ![](telas/tela-respirar.png)<br>**Respirar.** Exercício guiado, 4 segundos por fase | ![](telas/tela-musica.png)<br>**Música.** Spotify, com volume | ![](telas/tela-sistema.png)<br>**Sistema.** Sinal do Wi-Fi e estado da placa |
| ![](telas/tela-ajustes.png)<br>**Ajustes.** Endereço do painel e opções rápidas | ![](telas/tela-jogos.png)<br>**Jogos.** Emulador de NES, na [parte 16](#16-jogos-e-controle-sem-fio) | |

### Mostradores

![Mostradores](telas/grade-mostradores.png)

### O operário

A cada minuto ele troca as barras que mudaram. No resto do tempo, vive a rotina do dia: café de manhã, marmita no almoço, violão à noite e cama às 22h30. As roupas e o cenário seguem o clima de verdade.

| Você faz | Ele faz |
|---|---|
| Toca nele | Acena e solta corações |
| Arrasta e solta | Voa e cai |
| Toca numa barra do número | A barra cai e ele conserta |
| Toca no céu | Solta fogos |
| Bate uma palma | Leva um susto e pula |
| Bate duas palmas | Acena |
| Sopra no microfone | Vem uma rajada de vento |

| Montando a hora | Vento | Barra caída | Violão |
|---|---|---|---|
| ![](telas/anim/monta-hora.gif) | ![](telas/anim/vento.gif) | ![](telas/anim/derrubar-barra.gif) | ![](telas/anim/violao.gif) |

### Spotify na tela da hora

Com música tocando, aparece uma bolinha verde no canto de cima e o nome da faixa embaixo. **Toque em um dos dois** para abrir a gaveta: trocar de música, pausar e mudar o volume. Ela fecha no X, tocando fora, arrastando para a direita ou sozinha, depois de 15 segundos.

![Gaveta do Spotify](telas/anim/spotify-gaveta.gif)

### Bateria

![Bateria](telas/grade-bateria.png)

Fica ao lado do sinal do Wi-Fi. Verde com um raio é carregando, vermelho é 15% ou menos, e `--` é sem bateria. A porcentagem é calculada pela tensão, então é uma aproximação.

### Avisos

![Avisos](telas/grade-avisos.png)

Cada tipo tem cor e ícone próprios. O número vermelho no alto mostra quantos você ainda não viu; eles ficam na tela **Agenda**.

## 12. Modo simulação, para vitrine

Deixa o relógio se mostrando sozinho em exposição, loja ou vídeo. Ele passa por climas, horários, roupas, avisos e telas, em voltas de cerca de 1 minuto.

- **Ligar:** tela **Ajustes › Modo simulação › Iniciar**.
- **Sair:** segure o dedo na tela por 2 segundos.

![Sair da simulação](telas/simulacao-sair.png)

Tudo o que aparece é de exemplo, e os seus ajustes não mudam. **Os seus alarmes de verdade não tocam enquanto ela está ligada.** Se faltar energia, ela continua quando o relógio volta.

## 13. Atualizar sem perder os ajustes

1. Baixe a versão nova do projeto.
2. Grave de novo, como no [passo 3](#3-gravar-o-programa-no-relógio).

Wi-Fi, cidade, alarmes e Spotify continuam salvos. **Não use "Erase Flash"** (`erase_flash`), porque ele apaga tudo.

## 14. Problemas comuns

| O que acontece | O que fazer |
|---|---|
| `relogio.local` não abre | Confira se o aparelho está no mesmo Wi-Fi, e não na rede de convidados. Use o IP da tela **Ajustes**. Se o IP muda sempre, reserve um para o relógio no roteador |
| A rede Relogio-Construtor voltou a aparecer | O relógio não conseguiu entrar no seu Wi-Fi: senha errada, rede desligada ou longe. Configure de novo |
| Minha rede não está na lista | O relógio só vê redes de 2,4 GHz |
| O toque erra o lugar | Segure **BOOT** por 1 segundo e calibre |
| O toque está espelhado ou as cores estão trocadas | Painel, **Avançado** |
| Sem som | Confira o volume, o **Não perturbe** e o conector do alto-falante |
| A hora está errada | Ela vem da internet: confira o Wi-Fi. O fuso padrão é o de Brasília |
| O clima não bate com a janela | Confira a cidade em **Aparência**. O relógio usa a observação do aeroporto mais próximo quando existe, e a previsão do Open-Meteo |
| Bateria em `--` | Bateria desconectada, ou ligada em outro lugar que não o conector da placa |
| Spotify não conecta | O Redirect URI tem que ser idêntico ao do passo 10. Copie o endereço logo depois de autorizar: o código vence rápido |
| Botões do Spotify não fazem nada | Dê play uma vez no celular ou no computador. O Spotify só aceita comando com um aparelho ativo |
| Tela preta depois de gravar | Aperte **RESET**. Se continuar, grave de novo segurando **BOOT** |

Se nada resolver, abra uma *issue* no GitHub com a versão do firmware e uma foto da tela. Antes, confira se a foto não mostra o seu endereço de agenda, tópico do ntfy ou nome do Wi-Fi.

## 15. Para quem programa: a API do relógio

Tudo por HTTP, na rede local e sem senha.

```bash
# aviso simples
curl "http://relogio.local/notify?title=Oi&msg=Teste&src=chat"

# aviso completo
curl -X POST http://relogio.local/api/notify -H "Content-Type: application/json" \
  -d '{"src":"whatsapp","title":"Ana","msg":"Chego às 8","prio":3}'

# fuso horário (formato POSIX; este é o de Manaus)
curl -X POST http://relogio.local/api/settings -H "Content-Type: application/json" -d '{"tz":"<-04>4"}'
```

| Endereço | O que faz |
|---|---|
| `POST /api/notify` ou `GET /notify` | Mostra um aviso. Campos: `title`, `msg`, `from`, `src`, `prio` (5 fica até tocar). `src` pode ser `whatsapp`, `teams`, `email`, `chat`, `agenda`, `spotify`, `aviso` ou `alarme`, que toca |
| `GET /api/state` | Ajustes e estado em JSON. Inclui o endereço da agenda e o tópico do ntfy |
| `POST /api/settings` | Muda ajustes, com os mesmos nomes que aparecem em `state` |
| `POST /api/spotify` | `{"cmd":1}` toca ou pausa, `2` próxima, `3` anterior |
| `GET /api/bat` | Leituras da bateria em CSV |
| `GET /api/games` | Lista os jogos, o espaço livre e se o controle está ligado |
| `POST /api/games` | Recebe um arquivo `.nes` |
| `POST /api/games/cmd` | `{"find":true}` procura o controle, `{"intro":-1}` toca a abertura |
| `POST /api/restart` | Reinicia |

O código está comentado e dividido por assunto em [`firmware/src`](../firmware/src). A página [O código por dentro](CODIGO.md) explica como o operário funciona.

## 16. Jogos e controle sem fio

O relógio roda jogos de NES, com som. Os arquivos ficam na memória dele ou em um cartão microSD.

O atalho é o ícone de controle, no canto esquerdo. O ponto verde nele mostra que o controle está ligado.

| Atalho na tela da hora | Lista de jogos | Jogando |
|---|---|---|
| ![](telas/hora-atalho-jogos.png) | ![](telas/tela-jogos.png) | ![](telas/jogo-exemplo.png) |

Jogo das imagens: Zooming Secretary, de Shiru e PinWizz.

### Colocar um jogo

1. No painel do relógio, procure o cartão **Jogos** e toque em **Enviar jogo**.
2. Escolha um arquivo `.nes`. Se ele vier em `.zip`, abra o `.zip` antes.
3. O jogo aparece na lista. Dá para abrir ali em **Jogar** ou no próprio relógio.

![Jogos no painel](telas/painel-jogos.png)

O projeto já traz um jogo gratuito para testar, na pasta `jogo-livre`: o **Zooming Secretary**. Use só jogos livres ou que você tenha direito de usar. Este projeto não inclui nem indica jogos comerciais.

- **Espaço:** cerca de 3,3 MB na memória do relógio, com até 1 MB por jogo.
- **Compatibilidade:** alguns tipos de cartucho não funcionam. O painel avisa no envio.

### Jogos em um cartão microSD

> **Ainda não testado com um cartão de verdade.** O programa já lê o cartão, mas isso não foi conferido no aparelho. Se algo falhar, use o envio pelo painel.

1. Use um cartão formatado em **FAT32**.
2. Copie os arquivos `.nes` soltos ou para uma pasta chamada `jogos`.
3. Coloque o cartão na placa e abra a tela **Jogos**. O relógio lê o cartão cada vez que você entra nela.

Os jogos do cartão aparecem com **(SD)** no nome. O relógio nunca formata o cartão nem apaga os jogos dele. O que você salvar fica no próprio cartão, em um arquivo `.rsv` ao lado do jogo.

### Jogar

Abra a tela **Jogos** pelo ícone de controle na tela da hora, ou deslizando as telas. Você precisa do [controle sem fio](CONTROLE.md): o toque serve para escolher e pausar, mas não para jogar.

| Botão | O que faz |
|---|---|
| Direcional | Anda na lista e no jogo |
| A ou Start, na lista | Abre o jogo |
| A e B (ou X e Y) | Botões A e B do NES |
| R e L | A e B em turbo, sem precisar apertar várias vezes |
| L e R juntos, ou um toque na tela | Pausa e salva onde você parou |

Na pausa, escolha **continuar**, **voltar ao início do jogo** ou **salvar e sair**.

### Trocar os botões do controle

![Tela Controle](telas/tela-controle.png)

Na tela **Jogos**, toque em **Controle**. Os 12 botões aparecem na mesma posição do controle e acendem quando você aperta.

1. Toque na tela no botão que quer trocar.
2. Aperte no controle o botão que vai fazer o papel dele. Os dois trocam de lugar.

**Padrão** desfaz as trocas e **Procurar** chama o controle de novo. O painel do relógio tem as mesmas opções, no cartão **Jogos**:

![Botões do controle no painel](telas/painel-controle.png)

### O que muda enquanto você joga

- Avisos, Spotify, clima e agenda esperam. Os avisos aparecem quando você sai.
- **Os alarmes também não tocam durante o jogo.** Eles aparecem como aviso ao sair.
- O LED de trás muda de cor ao acaso e reage aos botões, com no máximo 3 clarões por segundo. Quem é sensível a luz piscando deve cobrir o LED.
- Para um jogo esquecido não calar o despertador, o relógio salva, pausa e volta para a hora: depois de **1 minuto** sem sinal do controle, ou de **10 minutos** sem uso com ele ligado.

### Problemas

| O que acontece | O que fazer |
|---|---|
| Aparece "PROCURANDO CONTROLE" | Ligue a chave do controle e espere alguns segundos. Se não vier, toque em **Controle** e depois em **Procurar**. Fora da tela Jogos, o relógio só procura sozinho quando está carregando |
| O jogo do cartão não aparece | Confira se o cartão está em FAT32 e saia e entre de novo na tela Jogos |
| O controle para de responder no meio do jogo | É uma falha conhecida. Desligue e ligue a chave do controle |
| "Tipo de cartucho não aceito" | O emulador não roda esse jogo |
| "Memória cheia" | Apague um jogo no painel. O que estava salvo dele também é apagado |
