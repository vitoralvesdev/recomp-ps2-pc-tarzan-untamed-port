@echo off
rem Pelo launcher, para valer a resolucao, o modo de janela e o 16:9 escolhidos nele.
if exist "%~dp0Tarzan Untamed.exe" (
  start "" "%~dp0Tarzan Untamed.exe" --play
) else (
  start "" /D "%~dp0runtime" "%~dp0runtime\TarzanUntamedRuntime.exe" "%~dp0original\extracted\SLES_503.50"
)
