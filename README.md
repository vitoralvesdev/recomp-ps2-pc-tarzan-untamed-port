# Tarzan Untamed — versão para Windows

<!-- Selo do RecompLauncher: descomentar quando a página do jogo existir.
<p align="center">
  <a href="https://recomplauncher.com/game/recomp-ps2-pc-tarzan-untamed-port"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>
-->

O jogo de PlayStation 2 **Tarzan Untamed** (na Europa, *Disney's Tarzan - Freeride*) recompilado para rodar direto no **Windows x64**, sem emulador. Projeto não oficial: você precisa do seu próprio disco (só a versão europeia, `SLES_503.50`, está em trabalho).

> **Em desenvolvimento (31/12/2026). Ainda não há versão jogável.** O disco foi extraído, o executável foi analisado no Ghidra e a recompilação está em andamento.

## Como jogar

Ainda não há download. A primeira versão jogável sairá em [Releases](https://github.com/vitoralvesdev/recomp-ps2-pc-tarzan-untamed-port/releases), com launcher próprio que instala a partir da sua ISO.

## Controles

Ainda não testados neste jogo.

## Requisitos

Windows x64. Placa de vídeo, processador, memória e espaço mínimos ainda não foram medidos.

## RecompLauncher

Integração com o [RecompLauncher](https://recomplauncher.com) planejada, como no port do Skate. O `recomplauncher.json` será publicado junto com a primeira versão que instale e abra.

## Desempenho

Ainda não medido.

## Como o port é feito

- [ran-j/PS2Recomp](https://github.com/ran-j/PS2Recomp), fixado no commit `e5636981a1c9de368f6b71e819c3dc188dfedbf4`, com as correções de [`vendor/PS2Recomp-port.patch`](vendor/PS2Recomp-port.patch) feitas no port [Disney's Extreme Skate Adventure](https://github.com/vitoralvesdev/recomp-ps2-pc-disneys-extreme-skate-adventure), que é a referência deste projeto.
- Ghidra 12.1.4 (perfil R5900, extensão Emotion Engine) para a análise do executável, que traz os nomes originais das funções.

## Quer contribuir?

Coloque o conteúdo do seu disco em `original/extracted/` e rode, na ordem:

```powershell
.\scripts\Compilar-Ferramentas.ps1
```

```powershell
.\scripts\Analisar-ELF.ps1
```

São necessários Visual Studio 2022 (C++), um JDK 21 ou mais novo e o Ghidra 12.1.4 em `tools\`. Detalhes no [histórico técnico](docs/historico-tecnico.md).

## Aviso legal

O jogo, seus personagens e marcas pertencem aos respectivos donos. Este é um projeto não oficial, sem vínculo com eles. O repositório não distribui ISO, dados originais, saves, código gerado a partir do jogo nem binários prontos.

O PS2Recomp e as alterações derivadas seguem a licença GPL-3.0 ([texto](vendor/LICENSE.PS2Recomp)).
