@echo off
rem Boton de Stream Deck: pantalla simhub
rem Stream Deck: Sistema > Abrir > elige este archivo. / Stream Deck: System > Open > pick this file.
set EXE=%~dp0..\app\control_dim.exe
set APP=%~dp0..\app\control_dim.pyw
if exist "%EXE%" ("%EXE%" pantalla simhub & exit /b)
where pyw >nul 2>nul && (pyw "%APP%" pantalla simhub & exit /b)
where pythonw >nul 2>nul && (pythonw "%APP%" pantalla simhub & exit /b)
where py >nul 2>nul && (py "%APP%" pantalla simhub & exit /b)
python "%APP%" pantalla simhub
