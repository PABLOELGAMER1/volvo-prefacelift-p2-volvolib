@echo off
rem Boton de Stream Deck: km off
rem Stream Deck: Sistema > Abrir > elige este archivo. / Stream Deck: System > Open > pick this file.
set EXE=%~dp0..\app\control_dim.exe
set APP=%~dp0..\app\control_dim.pyw
if exist "%EXE%" ("%EXE%" km off & exit /b)
where pyw >nul 2>nul && (pyw "%APP%" km off & exit /b)
where pythonw >nul 2>nul && (pythonw "%APP%" km off & exit /b)
where py >nul 2>nul && (py "%APP%" km off & exit /b)
python "%APP%" km off
