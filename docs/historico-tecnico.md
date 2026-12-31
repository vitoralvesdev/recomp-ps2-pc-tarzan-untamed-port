# Histórico técnico

## Disco e executável (31/12/2026)

- Disco: *Disney's Tarzan - Freeride (Europe) (En,Fr,De,Es,It)*, 107 arquivos, `BOOT2 = cdrom0:\SLES_503.50;1`, PAL.
- SHA-256 do executável: `bf2d1f8f286f69586b921477585452877179d8cbcd5a536da5dfd010195b13`.
- ELF compilado com Metrowerks, com `.symtab` (10.170 funções nomeadas, com tamanho) e `.debug`.
- Pede `IOPRP224.IMG`, `SIO2MAN`, `MTAPMAN`, `PADMAN`, `MCMAN` e `MCSERV` em `cdrom0:\MODULES\`; no disco só existe `IFCONFIG.IRX`.
- Ghidra 12.1.4, `r5900:LE:32:default`: importação e análise concluídas.

## Ferramentas

- O CMake e o JDK da pasta `tools\` do port do Skate rodam em integridade baixa e não gravam fora dela; os scripts usam o CMake do Visual Studio e o JDK instalado.
