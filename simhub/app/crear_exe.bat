@echo off
rem Crea control_dim.exe (no necesita Python para usarlo despues) / Builds control_dim.exe
rem Necesita Python instalado SOLO para crear el .exe. / Needs Python only to build it.
cd /d "%~dp0"
py -m pip install --upgrade pyinstaller || python -m pip install --upgrade pyinstaller
py -m PyInstaller --onefile --noconsole --name control_dim control_dim.pyw || python -m PyInstaller --onefile --noconsole --name control_dim control_dim.pyw
if exist dist\control_dim.exe (
  copy /y dist\control_dim.exe control_dim.exe >nul
  rmdir /s /q build dist
  del /q control_dim.spec
  echo.
  echo Listo / Done: control_dim.exe
) else (
  echo No se ha podido crear el .exe / Could not build the .exe
)
pause
