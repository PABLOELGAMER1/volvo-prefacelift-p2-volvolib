@echo off
rem Ensena los mensajes originales del DIM uno a uno (8 s cada uno). Con SimHub y el juego abiertos.
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
<nul set /p "=2" > C:\SimHubTemp\pantalla.txt
echo     1  Puerta conductor abierta
<nul set /p "=1" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo     2  Puerta pasajero abierta
<nul set /p "=2" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo     4  Puerta trasera izq. abierta
<nul set /p "=4" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo     8  Puerta trasera dcha. abierta
<nul set /p "=8" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo    16  Maletero abierto
<nul set /p "=16" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo    32  Parar vehiculo y volver a arrancar
<nul set /p "=32" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo    64  Comprobar refrigerante
<nul set /p "=64" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo   128  Bateria baja
<nul set /p "=128" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo   256  Sistema motor servicio urgente
<nul set /p "=256" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo   512  Transmision servicio necesario
<nul set /p "=512" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo  1024  Fallo de frenos
<nul set /p "=1024" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo  2048  Tapon de combustible abierto
<nul set /p "=2048" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
echo    31  Todas las puertas
<nul set /p "=31" > C:\SimHubTemp\avisos.txt
timeout /t 8 >nul
<nul set /p "=0" > C:\SimHubTemp\avisos.txt
timeout /t 3 >nul
del C:\SimHubTemp\avisos.txt
echo Fin. Vuelven los avisos del juego.
pause
