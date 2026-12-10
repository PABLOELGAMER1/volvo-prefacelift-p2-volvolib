@echo off
rem Pasa a la siguiente pantalla del ordenador de a bordo del DIM
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
set n=0
if exist C:\SimHubTemp\boton.txt set /p n=<C:\SimHubTemp\boton.txt
set /a n=(n+1) %% 100
<nul set /p "=%n%" > C:\SimHubTemp\boton.txt
