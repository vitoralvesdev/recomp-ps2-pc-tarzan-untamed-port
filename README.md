# Tarzan Untamed — port nativo para PC

Recompilação estática do jogo de PlayStation 2 **Tarzan Untamed** (na Europa, *Disney's Tarzan - Freeride*) para Windows x64, sem emulador. Projeto não oficial: você precisa da sua própria cópia do disco.

> **Em desenvolvimento. Ainda não há versão jogável.** O disco europeu (`SLES_503.50`) foi extraído e o executável está em análise e recompilação.

## Base do projeto

- [ran-j/PS2Recomp](https://github.com/ran-j/PS2Recomp), fixado no commit `e5636981a1c9de368f6b71e819c3dc188dfedbf4`, com as correções de [`vendor/PS2Recomp-port.patch`](vendor/PS2Recomp-port.patch).
- Fluxo aprendido no port [Disney's Extreme Skate Adventure](https://github.com/vitoralvesdev/recomp-ps2-pc-disneys-extreme-skate-adventure).

## Para desenvolver

Coloque o conteúdo do seu disco em `original/extracted/` e rode, na ordem:

```powershell
.\scripts\Compilar-Ferramentas.ps1
.\scripts\Analisar-ELF.ps1
```

São necessários Visual Studio 2022 (C++), um JDK 21 ou mais novo e o Ghidra 12.1.4 em `tools\`.

## Aviso legal

O jogo, seus personagens e marcas pertencem aos respectivos donos. Este repositório não distribui disco, dados originais, saves nem código gerado a partir deles. O PS2Recomp e as alterações derivadas seguem a licença GPL-3.0.
