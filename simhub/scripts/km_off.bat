@echo off
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
<nul set /p "=0" > C:\SimHubTemp\km.txt
echo Cuentakilometros: quieto
timeout /t 2 >nul
