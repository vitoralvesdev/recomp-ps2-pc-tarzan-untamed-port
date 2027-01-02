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

## Build

- Compile sempre por `scripts\Compilar-Port.ps1`. O build é **incremental por conteúdo** (`scripts\Build.Incremental.psm1`): após um build bem-sucedido guarda data e hash de cada fonte em `build\carimbos.tsv` e, no seguinte, o que só mudou de data (regerado, git) não é recompilado. O link usa `/LTCG:incremental`.
- Antes de compilar, rode `scripts\Compilar-Port.ps1 -Plano`: lista o que mudou e avisa se o código do jogo inteiro será recompilado, sem compilar nada.
- **Evite build completo** (dezenas de minutos). Não apague `build\`, não troque o gerador do CMake nem as opções de compilação sem necessidade.
- Mudar `ps2_runtime.h`, `ps2_runtime_macros.h` ou qualquer cabeçalho incluído por eles recompila os cerca de 10 mil arquivos do jogo. Prefira colocar o código em `.cpp` ou num cabeçalho que o código gerado não inclua.
- Se o build for interrompido ou falhar, o registro é descartado e o build seguinte segue só as datas.
- Rode o build em segundo plano.

## Regras

1. Ghidra/JDK: sempre por `scripts\Ghidra.Common.ps1`. O ELF traz símbolos (`analysis\symbols.txt`).
2. Não invente endereços, offsets ou comportamento de hardware: verifique no Ghidra ou em execução.
3. Git e GitHub em inglês; documentação e respostas em português.
4. Nunca versione disco, dados do jogo, saves ou código gerado.
5. `README.md` é a fachada (um item curto por correção); o detalhe vai em `docs/historico-tecnico.md`.
6. Não publique nada no RecompLauncher: o responsável sobe o jogo depois da primeira release testada.
