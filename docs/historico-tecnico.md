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
