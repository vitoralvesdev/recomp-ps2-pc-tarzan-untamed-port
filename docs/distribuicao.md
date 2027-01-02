# Distribuição

A release é montada no PC de desenvolvimento: o runtime contém código recompilado do disco, então o CI não a compila. O responsável precisa confirmar os direitos de redistribuição antes de publicar.

## 1. Montar o pacote

Com o repositório limpo (sem mudanças por commitar):

```powershell
.\scripts\Empacotar-Release.ps1
```

Saída em `dist\`: `TarzanUntamed-<versão>-windows-x64.zip` e `SHA256SUMS.txt`. A versão vem de `src\launcher\version.h`.

O ZIP leva só o launcher, o `recomplauncher.json`, o runtime com as DLLs, os textos traduzidos e as licenças. Nunca envie ISO, dados extraídos, saves ou logs.

## 2. Testar antes de publicar

1. Extraia o ZIP numa pasta nova.
2. Abra `Tarzan Untamed.exe`, instale pela ISO e jogue.
3. No RecompLauncher: Settings → Developers → Developer tools → Add a build, escolhendo a pasta extraída. A aba Developer não deve ter itens em vermelho. Configure pela página, mude um ajuste e aperte Jogar.

## 3. Publicar a release

Depois do teste, com a `main` atualizada:

```powershell
gh release create 0.10.0 .\dist\TarzanUntamed-0.10.0-windows-x64.zip .\dist\SHA256SUMS.txt --target main --title "Tarzan Untamed 0.10.0 para Windows" --notes-file .\docs\releases\0.10.0.md
```

## 4. Enviar ao RecompLauncher

1. Crie a conta de desenvolvedor gratuita em [recomplauncher.com](https://recomplauncher.com/hub), entrando com a conta do GitHub dona do repositório. A aprovação é manual.
2. Envie o repositório em [recomplauncher.com/submit](https://recomplauncher.com/submit?platform=pc).
3. No hub, em **Your Project's Pictures**, envie as imagens (PNG, JPG ou WebP, até 8 MB): capa 600×900, fundo 1920×620, logo com transparência, ícone 512×512 e grade 920×430.
4. Com a página no ar, descomente o selo no topo do `README.md`.

Regras deles: [guia do recomplauncher.json](https://recomplauncher.com/sdk-files/guide.md).

## Versões seguintes

Atualize `src\launcher\version.h`, `src\launcher\launcher.rc` (números e notas embutidas) e crie `docs\releases\<versão>.md` repetindo o histórico anterior.
