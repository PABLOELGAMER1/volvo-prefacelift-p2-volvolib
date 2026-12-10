@echo off
rem Quita el contacto del DIM aunque el juego siga abierto, espera a que guarde y avisa.
if not exist C:\SimHubTemp mkdir C:\SimHubTemp
<nul set /p "=0" > C:\SimHubTemp\contacto.txt
echo Contacto quitado. El cuadro guarda medias y parciales y se apaga solo.
echo NO cortes la corriente ni apagues el PC hasta que termine la cuenta atras.
echo (el Arduino tiene que seguir alimentado por el USB; SimHub puede cerrarse pasados 5 s)
for /l %%i in (135,-15,1) do (
  echo   Quedan %%i s
  timeout /t 15 /nobreak >nul
)
echo.
echo Listo: ya puedes apagar el PC o cortar la corriente.
echo Para volver a usar el contacto del juego: contacto_juego.bat
pause
