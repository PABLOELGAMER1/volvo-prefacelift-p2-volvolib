@echo off
rem Boton de Stream Deck: brillo auto
rem Stream Deck: Sistema > Abrir > elige este archivo. / Stream Deck: System > Open > pick this file.
set EXE=%~dp0..\app\control_dim.exe
set APP=%~dp0..\app\control_dim.pyw
if exist "%EXE%" ("%EXE%" brillo auto & exit /b)
where pyw >nul 2>nul && (pyw "%APP%" brillo auto & exit /b)
where pythonw >nul 2>nul && (pythonw "%APP%" brillo auto & exit /b)
where py >nul 2>nul && (py "%APP%" brillo auto & exit /b)
python "%APP%" brillo auto
