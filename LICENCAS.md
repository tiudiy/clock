# Licenças

| Parte | Licença | Autoria |
|---|---|---|
| O que não está listado abaixo | [MIT](LICENSE) | Tiudiy, com partes inspiradas no Sulphon OS v13, de Ishaan |
| `firmware/lib/nofrendo` | [GPL 2](firmware/lib/nofrendo/src/COPYING). A maioria dos arquivos cita, no cabeçalho, a GNU Library GPL 2 | Matthew Conte, Neil Stevens e [outros](firmware/lib/nofrendo/src/CREDITS), na versão do [retro-go](https://github.com/ducalex/retro-go), commit 4ced1206 |
| `controle-c3` | [AGPL 3](controle-c3/LICENSE) | Tiudiy. Usa a [ESP32-USB-Soft-Host](https://github.com/tobozo/ESP32-USB-Soft-Host) v1.1.1, de tobozo e sdima1357, baixada ao compilar |
| `jogo-livre` | Creative Commons Atribuição | Zooming Secretary, 2011, de Shiru e PinWizz (Alexei Bespalko) |

## O que isso quer dizer

- **Firmware:** os nossos arquivos são MIT, mas o programa compilado inclui o emulador. Se você distribuir o relógio gravado ou o arquivo compilado, trate o conjunto como **GPL 2**: mantenha os créditos e ofereça o código-fonte.
- **Controle:** se distribuir o programa do controle, ofereça o código-fonte sob a **AGPL 3**. O arquivo `pad_proto.h`, que existe nos dois programas, também pode ser usado como MIT.
- **Jogo de exemplo:** pode ser copiado, com o crédito aos autores.

Arquivos do Nofrendo alterados neste projeto: `nes/utils.h`, `nes/rom.c`, `nes/mmc.c`, `nes/cpu.c` e `mappers/map001.c`. Cada um traz um aviso no começo.
