@echo off
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
<nul set /p "=1" > C:\SimHubTemp\km.txt
echo Cuentakilometros: SUMA km
timeout /t 2 >nul
