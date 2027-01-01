# AGENTS.md — Tarzan Untamed (PS2 → Windows Static Recomp)

## Contexto

- Port de **Tarzan Untamed / Disney's Tarzan - Freeride** (PS2, PAL, `SLES_503.50`) para Windows x64.
- Repositório: `vitoralvesdev/recomp-ps2-pc-tarzan-untamed-port`.
- Referência de arquitetura e de fluxo: `vitoralvesdev/recomp-ps2-pc-disneys-extreme-skate-adventure`. Na dúvida, faça como lá.

## Estrutura

- `CMakeLists.txt`: compila o PS2Recomp (`tools\PS2Recomp`) como subprojeto e junta o código gerado.
- `recomp/ghidra.toml`: configuração do recompilador. `src/generated-ghidra/`: saída (não versionada).
- `src/host/`: entrada do runtime. `src/launcher/`: launcher. `src/platform/`: partes por sistema.
- `scripts/`, `ghidra-scripts/`, `vendor/`, `docs/`, `tools/` (versionada; nada é baixado para usar as ferramentas).

## Regras

1. Ghidra/JDK: sempre por `scripts\Ghidra.Common.ps1`. O ELF traz símbolos (`analysis\symbols.txt`).
2. Não invente endereços, offsets ou comportamento de hardware: verifique no Ghidra ou em execução.
3. Git e GitHub em inglês; documentação e respostas em português.
4. Nunca versione disco, dados do jogo, saves ou código gerado.
5. `README.md` é a fachada (um item curto por correção); o detalhe vai em `docs/historico-tecnico.md`.
6. Não publique nada no RecompLauncher: o responsável sobe o jogo depois da primeira release testada.
