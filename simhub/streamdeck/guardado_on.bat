@echo off
rem Boton de Stream Deck: guardado on
rem Stream Deck: Sistema > Abrir > elige este archivo. / Stream Deck: System > Open > pick this file.
set EXE=%~dp0..\app\control_dim.exe
set APP=%~dp0..\app\control_dim.pyw
if exist "%EXE%" ("%EXE%" guardado on & exit /b)
where pyw >nul 2>nul && (pyw "%APP%" guardado on & exit /b)
where pythonw >nul 2>nul && (pythonw "%APP%" guardado on & exit /b)
where py >nul 2>nul && (py "%APP%" guardado on & exit /b)
python "%APP%" guardado on
