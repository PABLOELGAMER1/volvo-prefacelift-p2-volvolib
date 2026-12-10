@echo off
rem Boton de Stream Deck: reset
rem Stream Deck: Sistema > Abrir > elige este archivo. / Stream Deck: System > Open > pick this file.
set EXE=%~dp0..\app\control_dim.exe
set APP=%~dp0..\app\control_dim.pyw
if exist "%EXE%" ("%EXE%" reset & exit /b)
where pyw >nul 2>nul && (pyw "%APP%" reset & exit /b)
where pythonw >nul 2>nul && (pythonw "%APP%" reset & exit /b)
where py >nul 2>nul && (py "%APP%" reset & exit /b)
python "%APP%" reset
