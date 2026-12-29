# Controle sem fio

Um controle USB comum, no formato do Super Nintendo, virou um controle sem fio para jogar no relógio. Quem faz isso é uma plaquinha **ESP32-C3 Super Mini**, presa atrás dele: ela lê o controle pelo próprio fio USB dele e manda os botões pelo ar para o relógio.

| Frente | Por trás |
|---|---|
| ![Controle de frente](fotos/controle-frente.jpg) | ![Montagem por trás](fotos/controle-atras.jpg) |

Não precisa abrir o controle. Só o cabo é cortado.

![O controle se desmontando](3d/controle-desmontando.gif)

O modelo em 3D foi desenhado a partir dessas fotos, então a posição das peças é aproximada.

## Como funciona

1. O C3 lê o controle por USB, **por programa**, porque ele não tem essa função no chip. Isso só serve para controles USB de baixa velocidade.
2. Ele envia o estado dos 12 botões por **ESP-NOW**, uma ligação direta entre placas ESP32, sem passar pelo roteador.
3. O relógio recebe e entrega ao jogo.

Medido com as placas perto uma da outra: **1,5 ms** de atraso médio no envio, 3,7 ms no pior caso, e nenhuma perda em 350 mensagens. A leitura do controle soma mais alguns milésimos.

## Peças

![Cada peça do controle, separada](3d/controle-pecas.png)

| Qtd | Peça | Observação |
|---|---|---|
| 1 | Controle USB no formato Super Nintendo | O das fotos é um **Knup KP-3124** (código USB `081F:E401`). Outros podem não funcionar |
| 1 | **ESP32-C3 Super Mini** | A placa das fotos é a V1601 |
| 1 | Módulo de carga **TP4056** com proteção, USB-C | O das fotos é o HW-373 V1.2.1 |
| 1 | Bateria de lítio de 3,7 V, 1 célula | A original tem 1.200 mAh |
| 1 | Chave liga e desliga | Alavanca pequena |

## Ligar o controle no C3

Corte o cabo com o controle **fora do computador**, no meio, para sobrar fio dos dois lados.

| Fio no controle das fotos | Função | Pino do C3 |
|---|---|---|
| Vermelho | alimentação | 5V |
| Preto | GND | G |
| Branco | D- | 4 |
| Amarelo | D+ | 3 |

> **As cores mudam de um controle para outro.** O mais comum é o D+ ser verde, e aqui ele é amarelo. Antes de ligar, use o multímetro na metade do cabo que ficou com o plugue para descobrir qual fio é o + e qual é o GND. Trocar os dois pode queimar o controle.

Essa é a ligação testada com o C3 ligado no **USB**. Se branco e amarelo estiverem trocados, não estraga: o programa percebe e corrige.

## Gravar o programa

1. Deixe a chave da bateria **desligada** e ligue o C3 no computador pelo USB.
2. Abra a pasta `controle-c3` no VS Code com PlatformIO e clique em **→ (Upload)**, como no [manual](MANUAL.md#3-gravar-o-programa-no-relógio). No terminal: `cd controle-c3` e `pio run -t upload`.
3. Abra o monitor serial (`pio device monitor`). Deve aparecer `controle 081F:E401` e, ao apertar um botão, uma linha que começa com `usb`.
4. No relógio, abra a tela **Jogos**. Ela passa a mostrar **CONTROLE LIGADO**. Não precisa parear nem informar a senha do Wi-Fi.

Se o código do seu controle for outro, os botões podem sair trocados. O ajuste fica na função `decode()`, em `controle-c3/src/main_usb.cpp`.

## Bateria

| Montagem | Fios |
|---|---|
| ![Módulo de carga, C3 e chave](fotos/controle-montagem.jpg) | ![Detalhe da ligação](fotos/controle-ligacao.jpg) |

A célula liga no módulo de carga (B+ e B-), e a saída dele (OUT+ e OUT-) alimenta o C3 passando pela chave. O esquema exato dos fios do original ainda não está documentado, então confira cada ligação com o multímetro.

- **Na bateria não há 5 V.** Uma célula entrega de 3 a 4,2 V. O controle das fotos funciona na bateria, mas outro pode não funcionar. Ainda não está confirmado em quais pinos do C3 ficaram a bateria e o fio vermelho no original.
- **Desligue a chave antes de ligar o C3 no computador**, para a bateria não ficar ligada junto com o USB.
- **Não solde direto na célula.** Prefira uma bateria pronta, com fios e proteção.
- **Cuidado com a cola quente.** Ela prende bem, mas o bico quente não deve encostar na célula. Prenda a bateria com fita dupla face ou suporte.
- **Confira a corrente de carga.** Esses módulos costumam vir ajustados para 1 A. Veja se a sua bateria aceita isso.
- Deixe a capa da célula inteira e nenhum contato exposto. Carregue sobre algo que não pegue fogo, com alguém por perto.

Leia também os [cuidados com as células](MONTAGEM.md#antes-de-copiar-cuidado-com-as-células) do relógio.

## Problemas

| O que acontece | O que fazer |
|---|---|
| O controle para de responder | É uma **falha conhecida**, ainda sem correção testada. Desligue e ligue a chave |
| O monitor mostra "controle nao encontrado" | Confira os 4 fios. O controle também pode não ser de baixa velocidade, e aí não funciona no C3 |
| O relógio mostra "PROCURANDO CONTROLE" | Fique na tela Jogos e chegue mais perto. Se não ligar, toque em **Controle** e depois em **Procurar** |

Para trocar a função dos botões, veja [a tela Controle](MANUAL.md#trocar-os-botões-do-controle) no manual.

O programa também tem uma versão que lê os botões soldados direto no C3 (`pio run -e botoes`). Ela compila, mas não foi testada.

## Licença

O programa do controle usa a biblioteca [ESP32-USB-Soft-Host](https://github.com/tobozo/ESP32-USB-Soft-Host) e tem licença AGPL 3, diferente do resto do projeto.
