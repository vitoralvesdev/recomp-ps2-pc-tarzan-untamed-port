# Idiomas (`languages/`)

Traduções do port de **Tarzan Untamed** (SLES_503.50). O disco já traz inglês, francês, espanhol, italiano e
alemão, escolhidos na primeira tela. Aqui entram os idiomas novos.

| Código | Nome |
| --- | --- |
| *(vazio)* | Textos do disco |
| `pt-BR` | Português (Brasil) |

A pasta guarda só a tradução: cada linha é o código da frase original (FNV-1a 64) e o texto novo.

```
languages/
  texts/<código>.tsv    código<TAB>tradução, UTF-8
  scripts/idiomas.py    extrair e conferir
```

## Como o jogo usa

O launcher (**Configurações → Launcher → Idioma do jogo**) grava `language=` no `config.ini` e abre o jogo com
`TARZAN_IDIOMA`. Na abertura, `src/host/language.cpp` monta ao lado da pasta do jogo uma cópia
(`<pasta>-pt-BR`) com atalhos para os arquivos originais e quatro arquivos reescritos: os textos do inglês e as
duas fontes. O disco original não muda.

- A tradução ocupa o lugar do **inglês**: na primeira tela, o item `ENGLISH` passa a se chamar `PORTUGUÊS`.
  As vozes continuam as do inglês.
- A fonte não tem `Ã` nem `Õ`. Eles são desenhados no lugar de `Ä` e `Ö`, com o til do `Ñ`. Por isso, com o
  português ligado, o alemão mostra `Ã` e `Õ` onde teria `Ä` e `Ö`.
- Os créditos continuam em inglês.

## Adicionar ou revisar um idioma

1. `python -I scripts/idiomas.py extrair <pasta-extraida-da-ISO> todas.tsv` (não versione este arquivo).
2. Escreva `texts/<código>.tsv` com `código<TAB>tradução`, em maiúsculas. Mantenha `\D`, `\n`, `\N`, `\v...`
   e os ícones de botão `{87}`, `{9A}`, `{9B}`.
3. `python -I scripts/idiomas.py conferir <pasta-extraida-da-ISO> texts/<código>.tsv`.
4. Para um código novo, acrescente a opção no launcher (`src/launcher/app.cpp` e `config.cpp`).
