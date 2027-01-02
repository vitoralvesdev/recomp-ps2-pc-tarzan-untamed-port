# Tarzan Untamed — versão para Windows

<!-- Selo do RecompLauncher: descomentar quando a página do jogo existir.
<p align="center">
  <a href="https://recomplauncher.com/game/recomp-ps2-pc-tarzan-untamed-port"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>
-->

<p align="center">
  <img src="docs/capa.png" alt="Capa de Disney's Tarzan Untamed para PlayStation 2" width="293">
</p>

<p align="center">
  <img src="docs/mosaico-menus.png" alt="Quatro capturas do jogo rodando no Windows: tela de título, menu principal, escolha de idioma e escolha do arquivo de jogo" width="100%">
</p>

O jogo de PlayStation 2 **Tarzan Untamed** (na Europa, *Disney's Tarzan - Freeride*) rodando direto no **Windows x64**, sem emulador. Projeto não oficial: você precisa da sua própria **ISO** (só a versão europeia, `SLES_503.50`, está em trabalho).

> **Em desenvolvimento (01/01/2027). Ainda não há download.** No PC de desenvolvimento o jogo abre, passa pelos menus, salva um jogo novo e carrega a primeira fase.

## Como jogar

Ainda não há download. A primeira versão jogável sairá em [Releases](https://github.com/vitoralvesdev/recomp-ps2-pc-tarzan-untamed-port/releases), com launcher próprio que instala a partir da sua ISO.

No launcher (no modelo do port do Skate, com instalação pela ISO e logs) você escolhe a resolução (512 x 448 até 4K), janela, sem borda ou tela cheia, e 16:9 ([detalhes](docs/historico-tecnico.md#resolução-widescreen-e-saves-01012027)):

- **Resolução:** o jogo é desenhado pela placa de vídeo, como no port do Skate.
- **16:9:** abre o campo de visão da câmera 3D, em vez de esticar a imagem; menus e textos ficam um pouco esticados. Câmera ainda não conferida em fase.
- **Saves:** arquivos comuns na pasta `saves\profile-1`. Carregar um save depois desta mudança ainda não foi testado.

## Controles

Teclado e controle funcionam ao mesmo tempo, como no port do Skate ([detalhes](docs/historico-tecnico.md#teclado-e-controles-02012027)). Ainda não testados em jogo.

| PS2 | Xbox | Teclado |
|---|---|---|
| Movimento | D-pad / analógico esquerdo | WASD ou setas |
| Analógico direito | Analógico direito | I J K L |
| Cruz / Círculo | A / B | Espaço ou X / C ou Esc |
| Quadrado / Triângulo | X / Y | Z / V |
| L1 / R1 | LB / RB | Q / E |
| L2 / R2 | LT / RT | Shift esquerdo / direito, ou 1 / 3 |
| L3 / R3 | Clique nos analógicos | Ctrl esquerdo / direito |
| Start / Select | Menu / View | Enter / Tab |

## Requisitos

Windows x64 e placa de vídeo com **OpenGL 4.6**. Processador, memória e espaço mínimos ainda não foram medidos.

## RecompLauncher

O pacote da release já está preparado para o [RecompLauncher](https://recomplauncher.com): instalação pela ISO, Jogar direto no jogo, ajustes na página do jogo e backup de saves. O jogo ainda **não** foi publicado lá: isso só acontece depois da primeira versão lançada e testada ([como publicar](docs/distribuicao.md)).

## Desempenho

- **Corpo dos personagens (a confirmar em jogo):** o Tarzan aparecia só com a cabeça porque o recompilador gravava errado as matrizes dos ossos.
- Correções do PS2Recomp atual (cópias de memória, envio de gráficos, threads e cálculo) e menos trabalho do PC a cada troca de programa gráfico.
- Os programas gráficos do console (VU1) capturados em jogo agora são traduzidos para código do PC, com o recompilador do port do Skate.
- **Fase ainda não confirmada:** os 50 fps sem travamentos não foram verificados. Um medidor grava no log onde o tempo é gasto.
- Som: o chip de áudio do console (SPU2) passou a ser emulado, com o eco (reverb).
- Launcher com texturas HD, guia de controles, limite de FPS, V-Sync e RetroAchievements (ainda não testados em jogo).
- Tradução para português do Brasil, com `Ã` e `Õ` novos nas fontes (Configurações → Launcher → Idioma do jogo; ainda não testado em jogo).
- Som mudo: os mapas de som não carregavam (o módulo de áudio não conseguia esperar suas próprias tarefas nem reaproveitar memória). Som confirmado em jogo.
- Vozes e vários efeitos mudos: os bancos de som carregavam pela metade. Conferido em jogo.
- Música travada com ruído ao voltar do pause. Ainda não conferido em jogo.
- Contorno duplicado no personagem e nas letras: a cópia do borrão de tela do jogo voltava deslocada. Ainda não conferido em jogo.
- Imagem embaçada: a redução para a tela usava uma cópia de metade da resolução. Ainda não conferido em jogo.
- A parte de baixo da imagem não é mais cortada (o jogo PAL usa 512 linhas). Ainda não conferido em jogo.
- Relógio do jogo segue o do computador (personagem acelerado) e fases destravadas de 25 para 60 fps (opções de 30, 50 e 60 no launcher). Ainda não testado em jogo.
- O processamento dos gráficos 3D (VU1) passou para um segundo núcleo do PC.

## Se algo não abrir

Ao relatar um problema, informe a tela ou fase, o que fez e o que aconteceu. **Nunca anexe ISO, saves ou arquivos do jogo.**

## Quer contribuir?

Fale antes com o responsável pelo projeto. Comece por [CONTRIBUINDO.md](docs/CONTRIBUINDO.md) e pelo [histórico técnico](docs/historico-tecnico.md).

## Aviso legal

O jogo, seus personagens, marcas e a capa pertencem aos respectivos donos. Este é um projeto não oficial, sem vínculo com eles. O repositório não distribui ISO, dados originais, saves nem binários do jogo.

O código do projeto é distribuído sob a [GPL-3.0](LICENSE). Há componentes de terceiros com licenças próprias ([procedência](docs/third-party-runtime/PROVENANCE.md)).
