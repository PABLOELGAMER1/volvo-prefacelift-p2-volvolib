@echo off
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
<nul set /p "=1" > C:\SimHubTemp\guardado.txt
echo Guardado cada 60 s: SI (diagnostico FF 86)
timeout /t 2 >nul
