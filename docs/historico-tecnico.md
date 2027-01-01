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
