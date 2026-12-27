# Relógio Avisos para Windows

Repassa para o Relógio Construtor os avisos de WhatsApp, Teams, Outlook e outros apps que chegam no Windows 10 e 11.

- **Usar:** dois cliques em `RelogioAvisos.exe`. O passo a passo e a solução de problemas estão no [manual, parte 7](../docs/MANUAL.md#7-avisos-do-computador-windows).
- **Gerar o seu:** dois cliques em `compilar.bat`. Usa o compilador que já vem no Windows e cria `pronto\RelogioAvisos.exe`. Quem tem o SDK do .NET pode usar `dotnet build -c Release`.
- **Testar:** `python teste.py`. Usa um relógio e um arquivo de notificações de mentira, sem mexer nos seus ajustes.

![Menu](../docs/telas/windows-menu.png)

## Como lê os avisos

1. **Central de notificações** (`UserNotificationListener`), o caminho oficial, com a sua permissão.
2. **Arquivo de notificações** (`wpndatabase.db`), aberto somente para leitura. É usado quando o Windows não oferece o primeiro caminho, ou quando você escolhe no menu. Se a permissão foi negada, o programa não troca sozinho.

Os ajustes ficam em `%APPDATA%\RelogioAvisos`. Para remover o programa, desmarque **Abrir junto com o Windows**, saia dele e apague o arquivo e essa pasta.

## O que já foi testado

A compilação, o teste automático e a leitura pelo arquivo passam em um Windows de verdade, a cada mudança. A leitura pela central de notificações com a permissão concedida e os avisos reais de WhatsApp e Teams ainda dependem de mais gente testando. Se algo falhar, use **Diagnóstico…** no menu e abra uma *issue*.
