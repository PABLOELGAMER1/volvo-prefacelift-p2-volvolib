@echo off
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
<nul set /p "=0" > C:\SimHubTemp\guardado.txt
echo Guardado cada 60 s: NO (solo al quitar la llave)
timeout /t 2 >nul
