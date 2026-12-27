# Como o relógio foi montado

Este é o relógio de verdade, com as peças que ele usa e a ordem para montar um parecido. A gravação e a configuração estão no [manual](MANUAL.md).

![O relógio girando](3d/girando.gif)

Quer ver de qualquer ângulo? Abra o [modelo 3D](3d/relogio.stl) e gire com o mouse, aqui mesmo no GitHub.

## Fotos

| Frente | Lateral direita | Por cima |
|---|---|---|
| ![Frente](fotos/frente.jpg) | ![Lateral direita](fotos/lateral-direita.jpg) | ![Por cima](fotos/de-cima.jpg) |

| Por trás | Por trás, lado do alto-falante | Por trás, lado do botão |
|---|---|---|
| ![Por trás](fotos/tras.jpg) | ![Lado do alto-falante](fotos/tras-esquerda.jpg) | ![Lado do botão](fotos/tras-direita.jpg) |

| Tela de ajustes | Botão apertado, filamento aceso |
|---|---|
| ![Tela de ajustes](fotos/tela-ajustes.jpg) | ![Luz acesa](fotos/luz-acesa.jpg) |

## As peças

![Peças](3d/pecas.png)

| Peça | Onde fica | Para que serve |
|---|---|---|
| Placa **ES3C28P** | Na frente, inclinada para trás | Tela, toque, microfone, som, Wi-Fi e processador |
| Alto-falante 8 Ω em caixinha | Lado esquerdo, atrás da placa | Alarmes e efeitos |
| 3 células de 3,7 V e 1600 mAh | Em pé, atrás da placa | Energia fora da tomada. Em paralelo, somam cerca de 4800 mAh |
| Módulo **TP4056** (HW-373 V1.2.1) com USB-C | Atrás das células | Carrega as células |
| Chave de alavanca metálica | Lado direito, em cima | Desliga só a placa. A luz e o carregador continuam na bateria |
| Botão com tampa amarela | Em cima, do lado direito | Acende o filamento |
| Filamento de LED amarelo-esverdeado | Lado direito, abaixo da chave | Luz de efeito, ligada direto na bateria |
| Fio de cobre grosso | Em toda a volta | Estrutura e pé |
| Fio de cobre fino | Em cima e atrás | Ligações da bateria |

## Antes de copiar: cuidado com as células

As células das fotos estão **sem capa e soldadas direto**. Funciona, mas não é o jeito mais seguro de repetir.

- **A estrutura toca nas latas.** A lata de uma célula cilíndrica é o polo **negativo**, e os topos, unidos por cobre, são o **positivo**. Uma chave de fenda ou um fio encostado nos dois lados fecha um **curto direto**, que esquenta em segundos e pode causar fogo.
- **Ferro de solda estraga célula.** O calor pode danificar a vedação e o separador por dentro.
- **Em paralelo, uma falha puxa as outras.** Células com tensões diferentes trocam corrente alta no momento em que são ligadas.

**Um jeito mais seguro de fazer igual**

1. Use um **suporte para células**, ou compre células com **abas já soldadas a ponto**. Não solde na célula.
2. Mantenha a **capa isolante** e o anel de isolação do polo positivo. Se quiser o visual metálico, use capa transparente.
3. Ligue em paralelo só células iguais, novas e com a **mesma tensão**, medida com multímetro.
4. Coloque um **fusível** no positivo e use um carregador com **circuito de proteção**.
5. Cubra as pontes de cobre de cima com tubo termorretrátil ou acrílico.
6. **Não use a estrutura como condutor.** Isole as células dela.
7. Carregue por **um USB de cada vez**, sobre uma superfície que não pegue fogo e com alguém por perto.

Sem prática com lítio, use uma **bateria pronta de 3,7 V, com proteção e conector de 1,25 mm**, ou só o cabo USB. O visual pode ficar o mesmo com cilindros de metal vazios.

## Passo a passo

Esta é uma ordem sugerida a partir das fotos do relógio pronto, para quem quer fazer um parecido.

1. **Teste a placa primeiro.** Grave o firmware e confira tela, toque, som e Wi-Fi no USB, como no [manual](MANUAL.md#3-gravar-o-programa-no-relógio). É bem mais fácil resolver um problema antes de soldar.
2. **Desenhe em papel** o contorno da placa, que mede 86 × 50 mm, e a altura das células. O papel vira o gabarito.
3. **Dobre a base.** Um fio faz a frente, as laterais e o trilho de baixo, atrás das células. Os cantos ficam arredondados se você dobrar em volta de um alicate de bico redondo.
4. **Dobre a moldura.** O segundo fio passa por baixo da placa, sobe pela direita, contorna o lugar do botão e vira o trilho de cima, atrás das células.
5. **Solde a estrutura vazia**, sem placa e sem células por perto. O cobre espalha muito calor: use um ferro forte, fluxo e lixe os pontos antes.
6. **Confira a inclinação.** A tela fica inclinada para trás, o que ajuda a ler de cima. No modelo 3D ela tem cerca de 28 graus, estimados pelas fotos.
7. **Encaixe a placa** e prenda pelos furos dos cantos. Não encoste o cobre nas soldas nem nos componentes de trás.
8. **Coloque o alto-falante** na lateral esquerda e ligue no conector da placa.
9. **Prenda a chave, o botão e o filamento** no lado direito. Ponha um **resistor** em série com o filamento, como explicado na [ligação elétrica](#a-ligação-elétrica).
10. **Deixe a energia por último.** Confira a polaridade com o multímetro antes de ligar, e procure curto entre positivo e estrutura.

## A ligação elétrica

```mermaid
flowchart LR
  USB1[USB-C do módulo] --> TP[Módulo TP4056]
  CEL[3 células em paralelo] <--> TP
  TP --> CH[Chave de alavanca] --> BAT[Entrada de bateria da placa ES3C28P]
  CEL --> BT[Botão amarelo] --> LED[Filamento de LED de 3 V]
  USB2[USB-C da placa] --> PL[Placa ES3C28P]
  BAT --> PL
```

- **Células:** as três em paralelo, ligadas no módulo de carga.
- **Placa:** recebe a energia do módulo pela **entrada de bateria** dela.
- **Chave:** desliga só a placa. O desenho mostra a chave no fio entre o módulo e a placa, que é o lugar esperado para essa função.
- **Filamento:** é de 3 V, vem direto da bateria e não passa pela chave. No relógio original, ele está **sem resistor**. O botão aparece no desenho porque, na foto, a luz está acesa com ele apertado.

O desenho mostra o caminho da energia, não cada fio. Confira a polaridade no conector da placa com um multímetro antes de ligar.

**Se for copiar, use um resistor no filamento.** Uma célula de lítio cheia chega a 4,2 V, acima dos 3 V do filamento. Sem resistor, a corrente sobe, o filamento esquenta e dura menos. A conta é:

`resistor (ohms) = (4,2 - 3,0) / corrente do filamento (em ampères)`

Para um filamento de 60 mA, por exemplo, dá 20 Ω. Use a corrente indicada pelo fabricante do seu.

O filamento e o botão são independentes do firmware: o relógio funciona igual sem eles.
