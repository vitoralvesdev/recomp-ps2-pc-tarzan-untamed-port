# Contribuindo

Fale antes com o responsável pelo projeto. O trabalho é feito em branches; a `main` só recebe mudanças por pull request.

## Preparação

- Windows x64 e Visual Studio 2022 (C++).
- Git LFS (parte das ferramentas em `tools\` é guardada por ele).
- O conteúdo do seu disco em `original/extracted/`.

Nunca versione disco, dados do jogo, saves ou código gerado.

## Compilar

Rode na ordem:

```powershell
.\scripts\Compilar-Ferramentas.ps1
```

```powershell
.\scripts\Analisar-ELF.ps1
```

```powershell
.\scripts\Recompilar.ps1
```

```powershell
.\scripts\Compilar-Port.ps1
```

```powershell
.\scripts\Compilar-Launcher.ps1
```

Para verificar o boot, com capturas e registros em `analysis\boot`:

```powershell
.\scripts\Testar-Boot.ps1 -Segundos 60
```
