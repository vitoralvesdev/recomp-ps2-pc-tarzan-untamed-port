# Histórico técnico

## Disco e executável (31/12/2026)

- Disco: *Disney's Tarzan - Freeride (Europe) (En,Fr,De,Es,It)*, 107 arquivos, `BOOT2 = cdrom0:\SLES_503.50;1`, PAL.
- SHA-256 do executável: `bf2d1f8f286f69586b921477585452877179d8cbcd5a536da5dfd010195b13`.
- ELF compilado com Metrowerks, com `.symtab` (10.170 funções nomeadas, com tamanho) e `.debug`.
- Pede `IOPRP224.IMG`, `SIO2MAN`, `MTAPMAN`, `PADMAN`, `MCMAN` e `MCSERV` em `cdrom0:\MODULES\`; no disco só existe `IFCONFIG.IRX`.
- Ghidra 12.1.4, `r5900:LE:32:default`: importação e análise concluídas.

## Ferramentas

- O CMake e o JDK da pasta `tools\` do port do Skate rodam em integridade baixa e não gravam fora dela; os scripts usam o CMake do Visual Studio e o JDK instalado.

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
- **Emendas no fundo dos menus:** linhas escuras entre os blocos da imagem em resolução alta, ainda não investigadas.

### Correções trazidas do port do Skate (01/01/2027, sem medição no Tarzan)

- `publishSnapshot` do agendador: no máximo um a cada 295.000 ciclos de EE; no Skate era cerca de 10% da thread do jogo.
- `dispatchGuestBranch`: uma leitura da tabela de funções por chamada.
- LTCG em `ps2_runtime` e no renderizador.
- **Não portada:** a thread de gráficos (`async_gfx`). O Tarzan alimenta o VIF1 pelo anel MFIFO e para no meio do fluxo por interrupção do VIF1; o desenho do Skate trata só envios inteiros de DMA. É o próximo passo se a fase continuar abaixo de 50 fps.

## Corpo dos personagens: VSQI com operandos trocados (01/01/2027)

Sintoma: só a cabeça do Tarzan era desenhada. O corpo é deformado no EE por `fn_vComputeDeformationOnObject`, que roda um microprograma de VU0 (`vcallms 0x0`) sobre a paleta de matrizes que `fn_vFillWorkMatrixPalette` grava na memória de dados da VU0 com `vsqi`.

Causa: o PS2Recomp lia `VSQI`/`VSQD` com os campos invertidos. Em `vsqi fs, (it++)` o endereço está no campo `ft` e o dado no campo `fs` (o contrário de `VLQI`). `vsqi vf2, (vi1++)` virava "grava `vf1` no endereço de `vi2`"; só a primeira linha de cada matriz (`vf1`, `vi1`) saía certa por coincidência.

Correção em `vu_translation_helpers.cpp` e no teste que afirmava a ordem antiga. No código regenerado muda apenas `fn_vFillWorkMatrixPalette`. Os demais tipos de instrução de VU0 usados pelo jogo foram conferidos por um exemplo de cada. Não verificado em jogo. O port do Skate tem o mesmo trecho no recompilador.
