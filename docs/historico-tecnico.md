# Histórico técnico

## Disco e executável (31/12/2026)

- Disco: *Disney's Tarzan - Freeride (Europe) (En,Fr,De,Es,It)*, 107 arquivos, `BOOT2 = cdrom0:\SLES_503.50;1`, PAL.
- SHA-256 do executável: `bf2d1f8f286f69586b921477585452877179d8cbcd5a536da5dfd010195b13`.
- ELF compilado com Metrowerks, com `.symtab` (10.170 funções nomeadas, com tamanho) e `.debug`.
- Pede `IOPRP224.IMG`, `SIO2MAN`, `MTAPMAN`, `PADMAN`, `MCMAN` e `MCSERV` em `cdrom0:\MODULES\`; no disco só existe `IFCONFIG.IRX`.
- Ghidra 12.1.4, `r5900:LE:32:default`: importação e análise concluídas.

## Ferramentas

- O CMake e o JDK da pasta `tools\` do port do Skate rodam em integridade baixa e não gravam fora dela; os scripts usam o CMake do Visual Studio e o JDK instalado.

## Base da recompilação (01/01/2027)

- [ran-j/PS2Recomp](https://github.com/ran-j/PS2Recomp) (GPL-3.0), fixado no commit `e5636981a1c9de368f6b71e819c3dc188dfedbf4`, com as correções de `vendor/PS2Recomp-port.patch`, feitas no port do Disney's Extreme Skate Adventure (referência deste projeto). As correções próprias do Tarzan estão em `tools/PS2Recomp`.
- Ghidra 12.1.4, perfil R5900 com a extensão Emotion Engine.

## Estado do boot (01/01/2027)

- Correções no runtime: fila MFIFO do VIF1 com parada por interrupção, comandos VIF divididos entre pacotes, contador COP0, cópia de imagem, buffers e profundidade no GS, retomada de chamada recursiva e posição das pilhas de callback.
- O rasterizador por software divide primitivas grandes entre os núcleos (menus de ~8 para ~21 quadros por segundo; fase em ~1).
- Vídeos do jogo são pulados.

## Resolução, widescreen e saves (01/01/2027)

### Renderizador de GPU

- Copiado do port do Skate (`native/original/graphics/gpu`, GPL-3.0, origem em `PROVENANCE.md`). Exige OpenGL 4.6. `TARZAN_RENDERER=software` volta ao rasterizador por software.
- O runtime ganhou `setHostPictureProvider` e `setHostDisplayAspect`: a janela desenha a textura do renderizador, sem cópia pela CPU.
- Resolução interna em `PS2X_GS_HW_SCALE`. Opções do launcher: 1x (512 x 448), 2x, 3x (padrão), 4x e 6x (3072 x 2688, o "4K").
- O renderizador limita escalas acima de 3x ao que o monitor mostra; aqui o limite considera as 512 colunas deste jogo. Em 1080p, o 4K vira 4x.
- Visto em execução (RTX 3060): menu de idiomas nítido em 16:9 (janela 1280 x 720) e em 4:3 (tela cheia 1920 x 1080).

### Widescreen

- `CAM_vAdjustCameraToViewport` (`0x3699c0`) monta o frustum da câmera 3D e chama `osrSetFrustum` (`0x3f4c80`), com retorno em `0x369a9c`.
- Em 16:9, só nessa chamada, esquerda e direita são multiplicadas por 4/3 (`src/host/port_setup.cpp`). Os planos de corte saem dos mesmos valores.
- **Não conferido em fase.** O `game.log` registra `[widescreen]` quando o ajuste age. Objetos sumindo nas laterais indicariam outro teste de visibilidade usando o ângulo antigo.
- Menus e HUD são 2D e ficam esticados.

### Saves

- O runtime já gravava o memory card em arquivos, em `mc0` ao lado do executável do disco. Agora usa `saves\profile-1` (`TARZAN_SAVE_ROOT`), como o port do Skate, dentro da pasta de dados do RecompLauncher.
- Os saves antigos de `mc0` são copiados uma vez quando a pasta nova está vazia (visto em execução). **Carregar o save pelo jogo ainda não foi testado.**

### Launcher e registro das mudanças

- Opções em `launcher\config.ini` (`render_scale`, `window_mode`, `widescreen`), também declaradas no `recomplauncher.json`.
- No repositório de desenvolvimento o launcher considera o jogo instalado; `Jogar.cmd` passa por ele.
- As mudanças no runtime estão em `vendor/PS2Recomp-tarzan.patch`, aplicado sobre `vendor/PS2Recomp-port.patch`.

### Desempenho

- Dentro da fase o jogo fazia cerca de 1 quadro por segundo com o rasterizador por software. **Não foi medido com o renderizador de GPU.** Se continuar lento, o próximo candidato é o VU1 interpretado (`ps2_vu1_native.h` e o gerador do port do Skate).
- O modelo do Tarzan aparecia incompleto com o software; ainda não reavaliado.

## Launcher próprio e medidor de desempenho (01/01/2027)

### Launcher

- `Tarzan Untamed.exe` passou a usar a interface do launcher do port do Skate: JOGAR, ATUALIZAÇÕES, INSTALAÇÃO, CONFIGURAÇÕES e LOGS. Substitui a janela simples anterior.
- Ficaram de fora o que é só do Skate (mods, idiomas, RetroAchievements, texturas HD, preparação de assets). Ainda não há capa do jogo nem ícone próprios.
- Instalação: valida `SYSTEM.CNF` (PAL), o ELF e o SHA-256 dele, extrai o disco para `{dados}\game` e grava `launcher\install-state.ini`.
- O contrato do RecompLauncher continua: `--prepare --game=<iso>` e `--play` (saída 20 se não instalado). O jogo é aberto com a pasta de logs como pasta de trabalho e a saída em `logs\game.log`.

### Medidor de desempenho

- O jogo escreve em `logs\game.log`, a cada 5 s, uma linha `[desempenho]`: trocas de tela do jogo por segundo, VSyncs, quadros da janela, tempo em VU1, VIF1, GIF e vértices, e o tempo e as esperas do renderizador de GPU.
- Cada microprograma de VU1 diferente é salvo em `logs\vu1\` (dado do jogo: não é versionado). É a entrada do recompilador de VU1 que o port do Skate usa (`tools/aot/vu/vu1_recomp.cpp`), ainda não portado para cá.
- Um aviso `[vu1] trabalho cortado` aparece se um trabalho de VU1 estourar o limite de ciclos, um dos suspeitos do modelo incompleto do Tarzan. Ainda não confirmado.

### Ritmo do jogo (do port do Skate)

O port do Skate tem um agendador próprio (`src/host/pc_scheduler.cpp`). Três mudanças dele, sem nada específico daquele jogo, foram levadas para o `EeScheduler` do runtime:

- A contabilidade de timers e IOP é acertada a cada ~256 ciclos, e não a cada bloco recompilado.
- O VBlank segue o relógio do computador (`TARZAN_NATIVE_VBLANK=0` volta ao anterior).
- Um VBlank muito atrasado reancora no presente, sem disparar os perdidos em fila.

Além disso, o VBlank passa a 50 Hz quando o jogo pede vídeo PAL; antes era sempre 60 Hz. Antes da mudança, nos menus, o medidor mostrava cerca de 40 VSyncs por segundo.
- O launcher guarda o log da partida anterior em `logs\game-anterior.log`.

## VU1 recompilada, IOP e som (01/01/2027)

### VU1

- `tools/vu-aot` traz o recompilador e o núcleo de VU do port do Skate (GPL-3.0). O núcleo substitui o interpretador do runtime; programa sem versão compilada continua interpretado.
- A entrada são as imagens de 16 KB que o jogo grava em `logs\vu1\`; a saída vai para `src\generated-vu\` (não versionada). `Compilar-Port.ps1` gera sozinho quando há capturas. Havia 13, de uma fase.
- Gerado em modo exato (`VU1_RECOMP_EXACT_FMAC=1`, `VU1_RECOMP_NORM_LOADS=1`). No modo rápido, o verificador (`PS2X_VU1_VERIFY=1`) apontou diferenças no acumulador e em flags de status. O modo exato **não foi verificado em execução**.

### IOP

- O IOP interpretado passa a rodar em blocos de 4096 ciclos de EE e o tempo dele aparece como `iop=` na linha `[desempenho]`.

### Em aberto

- **Travamento:** num teste com o verificador ligado, o jogo caiu para 5 fps com VU1 e GPU quase ociosas. A causa não é conhecida; a próxima partida com `iop=` ajuda a separar.
- **Som:** os módulos do disco (`LIBSD`, `SDRDRV`, `SNDCDRT`) são carregados e executados, mas o SPU2 em `ps2xIOP` só guarda registradores: não há vozes nem mixagem. Os arquivos de áudio já estavam extraídos (os 107 arquivos da ISO conferidos).
- **Emendas no fundo dos menus:** linhas escuras entre os blocos da imagem em resolução alta. Os blocos são triângulos, que não tinham o limite de amostragem dos sprites; triângulos que formam um retângulo reto passaram a tê-lo (02/01/2027, falta compilar e conferir).

### Correções trazidas do port do Skate (01/01/2027, sem medição no Tarzan)

- `publishSnapshot` do agendador: no máximo um a cada 295.000 ciclos de EE; no Skate era cerca de 10% da thread do jogo.
- `dispatchGuestBranch`: uma leitura da tabela de funções por chamada.
- LTCG em `ps2_runtime` e no renderizador.
- **Não portada:** a thread de gráficos (`async_gfx`). O Tarzan alimenta o VIF1 pelo anel MFIFO e para no meio do fluxo por interrupção do VIF1; o desenho do Skate trata só envios inteiros de DMA. É o próximo passo se a fase continuar abaixo de 50 fps.

## Corpo dos personagens: VSQI com operandos trocados (01/01/2027)

Sintoma: só a cabeça do Tarzan era desenhada. O corpo é deformado no EE por `fn_vComputeDeformationOnObject`, que roda um microprograma de VU0 (`vcallms 0x0`) sobre a paleta de matrizes que `fn_vFillWorkMatrixPalette` grava na memória de dados da VU0 com `vsqi`.

Causa: o PS2Recomp lia `VSQI`/`VSQD` com os campos invertidos. Em `vsqi fs, (it++)` o endereço está no campo `ft` e o dado no campo `fs` (o contrário de `VLQI`). `vsqi vf2, (vi1++)` virava "grava `vf1` no endereço de `vi2`"; só a primeira linha de cada matriz (`vf1`, `vi1`) saía certa por coincidência.

Correção em `vu_translation_helpers.cpp` e no teste que afirmava a ordem antiga. No código regenerado muda apenas `fn_vFillWorkMatrixPalette`. Os demais tipos de instrução de VU0 usados pelo jogo foram conferidos por um exemplo de cada. Não verificado em jogo. O port do Skate tem o mesmo trecho no recompilador.

## Correções do PS2Recomp upstream e captura da VU1 (01/01/2027)

Partida do responsável com o executável das 03:18: cerca de 16 fps na fase, VU1 em 54% do tempo, GPU em 20%.

Trazidas de `ran-j/PS2Recomp` (posteriores ao commit fixado): cadeias de DMA longas não são mais cortadas em 4096 tags e TADR/ASR ficam no formato do DMAC (`0d4ef9de`); `read128`/`write128` alinham em vez de lançar exceção (`a4dabd47`; o caminho rápido já tinha a correção); deslocamentos MMI usam `sa[3:0]` (`7214150c`); `VCALLMSR` lê `CMSAR0` (`de1bf51b`); `CVT.S.W` arredonda para zero (`4a2fad22`); chamadas de thread do kernel devolvem o id e a prioridade volta ao inicial (`acf2354a`, `5810e207`, `5261e834`). O upstream não tem ganho de desempenho pronto (o ramo `feature/performance-patch-1` tem dois commits de rascunho).

Desempenho: a captura da VU1, ligada no jogo normal, calculava um hash dos 16 KB de microcódigo a cada envio, além do hash da busca do programa compilado, e o cache de 8 imagens era menor que as 13 em uso. Agora a imagem é identificada por comparação num cache de 32 e salva só na primeira vez. A VU1 passa a ser gerada com blocos de 32 pares, como no Skate. O ganho não foi medido.

## VU1 em thread própria (01/01/2027)

O EE continua interpretando o VIF1 (travamentos e interrupções iguais); escritas na memória da VU1, `MSCAL`/`MSCNT`, `MSKPATH3` e envios ao GIF vão para uma fila consumida por outra thread (`ps2_mtvu.cpp`). O EE só espera quando lê a memória da VU1 ou o GS. A coluna `espera-vu1` do log mostra essa espera; `PS2X_MTVU=0` desliga. Estimativa, não medida: de cerca de 16 para 29 fps na fase, ainda abaixo da meta de 50.

## Som: SPU2 emulado (01/01/2027)

O jogo carrega os módulos do disco (`LIBSD`, `SDRDRV`, `SNDCDRT`) no IOP emulado, mas o SPU2 era só um armazenamento de registradores: o DMA não levava dados a lugar nenhum. Agora `ps2xIOP/.../iop_spu2.cpp` emula os 2 núcleos de 24 vozes (ADPCM, envelope, ruído), o reverb (24 kHz, FIR de 39 pontos), os 2 MB de memória de som, o DMA nos dois sentidos, o AutoDMA (música em fluxo) e as interrupções. O mapa de registradores foi conferido no SPU2 do PCSX2. Ficaram de fora a modulação de pitch e a varredura de volume. A saída é um fluxo próprio de 48 kHz.

Para o som não depender da velocidade do jogo, o IOP passou a seguir o relógio do computador em vez das instruções do EE.

Um teste isolado do chip passou (vozes, laço, envelope, DMA, AutoDMA, interrupção por endereço, reverb). O som não foi ouvido em jogo.

## Build incremental por conteúdo (01/01/2027)

Um build levava dezenas de minutos porque o MSBuild compara datas: o recompilador do EE regravava os cerca de 10 mil arquivos do jogo e o da VU1 apagava e recriava os seus, mesmo sem mudança. `scripts/Build.Incremental.psm1` guarda data e hash de cada fonte após um build bem-sucedido e, antes do próximo, devolve a data antiga a quem não mudou de conteúdo. O link passou a `/LTCG:incremental` e os projetos compilam em paralelo. `Compilar-Port.ps1 -Plano` mostra o que mudou sem compilar. Mudar um cabeçalho que o código do jogo inclui (`ps2_runtime.h`, `ps2_runtime_macros.h` e os incluídos por eles) ainda recompila tudo, e o `-Plano` avisa.

## Busca de bancos de som pelo nome (01/01/2027) — não resolveu o silêncio

Sem som, com o chip iniciado e a memória de som vazia. O jogo registra as pastas de som (`SOUND` e `SOUND\<idioma>`) em `SetSoundDirectory` (0x3692d0), chamada só quando o idioma ativo muda (`CLanguageManager::SetActiveLanguageID`, 0x47d040). **Correção do diagnóstico:** o jogo também chama `SetSoundDirectory` direto na inicialização (0x35e2f4, depois de carregar `GameSnd` em 0x35e2dc) e nenhum log do jogo tem `Sound ERROR`, então esta não é a causa comprovada do silêncio. No teste isolado, sem pastas registradas, o `SNDCDRT` pede os bancos só pelo nome e não os acha. Nesse caso `iop_cdvd.cpp` procura em `SOUND` e em `SOUND\ENGLISH`. Reproduzido com os módulos do disco num teste isolado: sem a correção nenhum banco carrega; com ela, os comandos 0x1A e 0x1D respondem sucesso e os dados vão para o SPU2.

## Personagem acelerado e fases a 25 fps (01/01/2027)

O motor mede o tempo só por `Timer_ReadRDTSC` (0x496620), que lê o COP0 Count. No port o Count soma ciclos estimados a cada volta de laço e, nas esperas vazias, corre à frente do tempo real. A função passou a ser substituída por uma que devolve o relógio do computador a 294,912 MHz. O mesmo desvio aparece em outros ports com PS2Recomp (KillzoneRecomp).

A 25 fps é escolha do jogo: `GAM_InitEngineState_Playing` grava 1 no byte 0x6b00b8 (troca de quadro a cada 2 VBlanks) em todo mapa que não seja `menu`. O byte agora é zerado a cada quadro; `TARZAN_FPS=30` mantém o original. Nada disto foi testado em jogo.

## Imagem cortada embaixo e barras laterais (01/01/2027)

O jogo PAL desenha 512 linhas (`sceGsSetDefDBuff`, 0x3f8828) e o renderizador mostrava só 448; o limite passou a 512. As barras laterais vêm da janela maximizada, mais larga que 16:9; em "Sem borda" a área é a tela inteira. No mapa "menu" a câmera mantém a largura e corta em cima e embaixo, para o fundo preencher 16:9 sem esticar (falta compilar). Ainda não conferido em jogo.

## Launcher: ajustes trazidos do port do Skate (01/01/2027)

Opção **Texturas** HD/Originais (`textures` no config.ini, `DISNEY_TEXTURES` no jogo), botão **Ver controles** em Pastas e dados e limpeza de variáveis de desenvolvimento antes de abrir o jogo. Falta compilar o launcher e testar. Limite de FPS, V-Sync, RetroAchievements e idiomas vieram depois (abaixo).

## Limite de FPS, V-Sync e RetroAchievements (01/01/2027)

Launcher: **Limite de FPS** 30/50/60 (`TARZAN_FPS`; o padrão é 60, com VBlank de 60 Hz por `PS2X_VBLANK_HZ`, e 50 é o ritmo PAL), **V-Sync** (`TARZAN_VSYNC`) e conta da RetroAchievements em Configurações → Launcher (`TARZAN_RA_CONFIG`). O jogo usa a rcheevos v12.5.0 (MIT, `vendor/rcheevos`), avalia as conquistas a partir do relógio do motor e desenha os avisos por cima do quadro (`g_ps2HostOverlay` em `ps2_runtime.cpp`). O conjunto de PS2 no site parece ser o jogo 22605, ainda não confirmado, e a edição europeia pode não estar vinculada a ele. Falta compilar e testar.

Não feito: mods (não há mods de Tarzan).

## Tradução para português (01/01/2027)

Textos em `BINARY/BIG/LOC/ETF.000` + `ETF.FAT`, em blocos LZO1X (`BF_ReadBlock`, 0x475740). Cada `.etf` guarda no byte 12 a soma dos bytes das frases e dos nomes internos (`CDictionnary::CalculateCheckSum`, 0x47b670; confere nos 85 arquivos). As fontes são `font.bin` e três texturas em `FIX_DATA`; o registro de cada letra é seguido da referência da textura.

`src/host/language.cpp` monta ao lado do disco uma cópia com hard links e reescreve os quatro arquivos: os arquivos trocados vão para o fim do `.000`, sem compressão, e a FAT aponta para eles. `Ã` e `Õ` são desenhados nos lugares de `Ä` e `Ö`. O módulo foi compilado e rodado sozinho: 239 frases trocadas em 17 arquivos, somas corretas e originais intactos. **Não testado no jogo**: falta ver se o motor aceita os blocos sem compressão e se frases mais longas cabem nas telas.

## Imagem embaçada e lentidão crescente (01/01/2027)

A imagem interna (2048x2048 com o preset 4K, limitado a 4x) era reduzida para a janela com mipmaps e filtro trilinear sempre que passava de 1,25x a altura da janela; em 1080p isso amostrava quase só o nível de metade do tamanho. Os mipmaps ficaram só para reduções acima de 2x nos dois eixos.

Na partida de teste o jogo caiu de 49 para 5 fps com a VU1 a 96% quando apareceram 7 microprogramas novos em `logs\vu1`, ainda não recompilados (rodam interpretados). O build seguinte os converte em C++. A parada da janela no fim da partida não tem causa confirmada.

## Som mudo: mapas de som não carregavam (01/01/2027)

No jogo, o comando 29 do SNDCDRT (carregar mapa) devolvia o próprio nome e o comando 32 devolvia 0 eventos: o jogo não tinha nada para tocar. No console o tratador de um pedido RPC é uma thread; no emulador de IOP ele é uma chamada direta, e isso causava três falhas:

- `DelayThread`, `WaitSema` e a DMA do SPU2 não avançavam durante o pedido, então o módulo girava esperando até o limite de instruções e abandonava o pedido;
- `GetThreadId` devolvia 0, que os cadeados do módulo leem como "sem dono";
- `sysmem` nunca reaproveitava memória liberada, e a carga do mapa da fase ficava presa pedindo blocos de tamanho zero.

Um teste isolado que envia os pedidos do jogo, sem pausa entre eles, reproduziu os três valores do log. Com a correção os mapas `Fix`, `Menu` e `w1_1_gm` carregam e devolvem eventos. No mesmo teste, 12 de 12 eventos do menu, pedidos com parâmetros fixos (canal 0, volume padrão), geraram áudio no SPU2. Falta ouvir no jogo, onde os parâmetros vêm do próprio jogo.

**Confirmado em jogo (02/01/2027):** o responsável ouviu o som numa partida com o build de 01/01.

## Teclado e controles (02/01/2027)

O backend de pad do PS2Recomp (`ps2_pad.cpp`) só lia o teclado quando não havia nenhum controle, não movia o analógico pelo teclado e lia apenas o primeiro aparelho enumerado. Num PC com um controle ligado, o teclado ficava mudo; um aparelho sem mapeamento na primeira posição deixava o controle bom sem resposta.

`src/host/pc_pad.cpp` o substitui, no modelo do port do Skate:

- teclado sempre ativo; WASD/setas também movem o analógico esquerdo e IJKL o direito;
- toques de tecla mais curtos que o intervalo entre duas leituras do jogo são guardados;
- zona morta radial de 18% nos analógicos;
- diferença do Skate: como o jogo é de um jogador, todos os controles conectados valem para ele;
- controles XInput e os que o raylib já conhece (PS3, PS4, PS5, Switch Pro, 8BitDo, Logitech, entre outros) funcionam direto. Para os demais, um `gamecontrollerdb.txt` (formato do SDL) na pasta de dados é carregado na abertura;
- o log lista cada controle conectado (`[input] controle N: nome`).

Não testado em jogo. A lógica é coberta por `tests/pc_pad_test.cpp` (raylib simulado), que o GitHub Actions roda junto com o build do launcher.

## Bancos de som carregados pela metade (02/01/2027)

O `WaitEventFlag` com que a LIBSD espera o fim de cada envio ao SPU2 não esperava quando chamado dentro de um pedido RPC. O canal seguia ocupado e, em cada mapa, só o primeiro pedaço do banco chegava à memória de som; o banco do idioma (`MAPS.LM1`) não chegava. No teste isolado, os sons audíveis de `w1_1_gm` passaram de 35 para 184 dos 207, incluindo os 16 do banco em inglês. Os demais são tocados pelo módulo com pitch ou volume zero, ou não ligam voz; não investigado. No jogo, o responsável confirmou que o som saiu (02/01/2027).

## Imagem duplicada no personagem e nas letras (02/01/2027)

`GAM_InitEngineState_StartProgram` liga o borrão de tela do jogo (`osrSetGlobalBlurParams(1, 256, 256, 0.5)`, `0x3f8450`), e `osrSwapBuffer` mistura a cada quadro, por cima da imagem, uma cópia reduzida de 512x512 para 256x256 e ampliada de volta (`blurDoBlur`, `0x3f7890`). Os retângulos têm os cantos em meio pixel (`XYOFFSET` + 0,5). O GS amostra o pixel n na coordenada n e o OpenGL em n + 0,5; pela conta, a cópia voltava 1,5 pixel do PS2 para cima e para a esquerda e aparecia como um segundo contorno.

Agora um sprite que lê um alvo de renderização e tem as bordas em meio pixel é deslocado meio pixel, cobrindo exatamente os pixels do GS (`gs_hw_backend.cpp`). Texturas comuns e triângulos não mudam. `TARZAN_BLUR=0` desliga o borrão, para diagnóstico. **Não conferido em jogo.**

## Música travada depois do pause (02/01/2027)

Ao pausar, o SNDCDRT desliga os 16 canais de fluxo; ao voltar, religa cada um no ponto onde parou e conta que o início do laço continue no começo do trecho. O SPU2 emulado copiava o endereço inicial para o do laço ao ligar a voz, então o canal repetia só o final do trecho, a interrupção que pede o próximo bloco nunca chegava e a leitura do disco parava. Ligar a voz agora não muda o início do laço (como no PCSX2, `V_Voice::Start`). No teste isolado, a leitura volta depois do pause. Não ouvido em jogo.

## Pacote da release para o RecompLauncher (02/01/2027)

- O RecompLauncher só lê o `recomplauncher.json` que vai dentro do ZIP da release. `scripts/Empacotar-Release.ps1` monta `TarzanUntamed-<versão>-windows-x64.zip` com o launcher, o manifesto, o runtime e as DLLs dele, os textos traduzidos e as licenças, e confere que o manifesto aponta para o que está no pacote.
- Manifesto: além de resolução, janela e widescreen, agora mostra texturas, limite de quadros, V-Sync e idioma.
- Licença do projeto: GPL-3.0 (`LICENSE`), a mesma do PS2Recomp e do renderizador.
- O CI não monta o pacote: o runtime precisa do disco.

## Pele do Tarzan sem cor (02/01/2027) — em investigação

Sintoma: nas fases, a pele do Tarzan aparece branco-acinzentada.

- A textura no disco (`tz_tz_01.tsd`) é bronzeada; cabelo, tanga e corda da mesma textura saem certos.
- A regata branca do caçador também chega à tela azulada (cerca de 33% de vermelho, 38% de verde e 44% de azul), ou seja, o desvio está na luz dos personagens.
- `light.bin` da primeira fase tem uma luz ambiente azulada (0,30 / 0,35 / 0,42), próxima dessa proporção, e luzes amareladas que não aparecem nos personagens. A ambiente é somada no EE; as outras são calculadas na VU1.

**Causa ainda não identificada e nada corrigido.** Um registro temporário em `src/host/port_setup.cpp` grava no `game.log`, a cada 5 s, as luzes da fase (`[luz-fase]`) e as que chegam a cada objeto iluminado (`[luz-obj]`). Falta uma partida com ele; o registro sai junto com a correção.
