@echo off
rem RESET largo del ordenador de a bordo: pone a cero la media que se ve en el DIM
rem (velocidad media o consumo medio). Antes pon esa pantalla con siguiente_pantalla.bat.
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
set n=0
if exist C:\SimHubTemp\reset.txt set /p n=<C:\SimHubTemp\reset.txt
set /a n=(n+1) %% 100
<nul set /p "=%n%" > C:\SimHubTemp\reset.txt
echo RESET mandado: la media se pone a cero en unos 5-15 s.
timeout /t 3 >nul
