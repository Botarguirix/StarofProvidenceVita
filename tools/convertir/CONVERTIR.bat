@echo off
rem Conversor de datos de Star of Providence para PS Vita. Usa TU copia de Steam; no descarga ni envia el juego.
rem Uso: arrastra la carpeta del juego sobre este archivo, o abrelo y pega la ruta.
setlocal
set "AQUI=%~dp0"
set "JUEGO=%~1"
if not defined JUEGO set /p "JUEGO=Ruta de la carpeta del juego (rama legacyrotp, version Linux): "
if not defined JUEGO goto sinjuego
set "JUEGO=%JUEGO:"=%"
if exist "%JUEGO%\assets\game.unx" set "JUEGO=%JUEGO%\assets"
if not exist "%JUEGO%\game.unx" goto sinjuego

echo Comprobando la version del juego...
certutil -hashfile "%JUEGO%\game.unx" SHA256 | findstr /i /c:"80b6cddc58a653de52727ded3a5e3afbd3cfe49df4ada578c8f8401528582a86" >nul
if errorlevel 1 goto otraversion

set "SALIDA=%AQUI%para_la_vita\ux0\data\starofprovidence"
if not exist "%SALIDA%\game" mkdir "%SALIDA%\game"
echo Convirtiendo los datos...
"%AQUI%vsconv.exe" all "%JUEGO%\game.unx" "%JUEGO%" "%SALIDA%"
if errorlevel 1 goto fallo
echo Copiando las salas, la musica y los sonidos...
copy /y "%JUEGO%\*.ogg" "%SALIDA%\game\" >nul
if errorlevel 1 goto fallo
xcopy /s /y /i /q "%JUEGO%\*.roo" "%SALIDA%\game\" >nul
if errorlevel 1 goto fallo

python -c "import PIL" >nul 2>nul
if errorlevel 1 goto sinlogros
echo Bajando los iconos de los logros de la pagina publica de Steam...
python "%AQUI%logros_iconos.py" "%SALIDA%\vsdata\logros"
if errorlevel 1 goto sinlogros
goto listo

:sinlogros
echo.
echo AVISO: sin lista de logros. El juego funciona igual. Para tenerla instala Python 3,
echo ejecuta "python -m pip install pillow" y vuelve a abrir este conversor.

:listo
echo.
echo LISTO. Copia la carpeta "para_la_vita\ux0\data\starofprovidence" a ux0:data/ en tu Vita.
pause
exit /b 0

:sinjuego
echo No encuentro game.unx en esa carpeta. Ver LEEME.txt.
pause
exit /b 1

:otraversion
echo Ese game.unx es de otra version. Hace falta la rama legacyrotp, version Linux. Ver LEEME.txt.
pause
exit /b 1

:fallo
echo La conversion ha fallado. Revisa el espacio en disco y el mensaje de arriba.
pause
exit /b 1
