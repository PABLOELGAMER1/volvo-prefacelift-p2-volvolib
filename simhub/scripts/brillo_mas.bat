@echo off
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
set n=255
if exist C:\SimHubTemp\brillo.txt set /p n=<C:\SimHubTemp\brillo.txt
set /a n=n+32
if %n% GTR 255 set n=255
<nul set /p "=%n%" > C:\SimHubTemp\brillo.txt
echo Brillo del cuadro: %n% / 255
timeout /t 1 >nul
