@echo off
rem Arranca temperatura_real.ps1 en segundo plano (minimizado).
rem Para que arranque solo con Windows: Win+R, escribe shell:startup y copia ahi un acceso directo a este .bat
start "Temperatura DIM" /min powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0temperatura_real.ps1"
