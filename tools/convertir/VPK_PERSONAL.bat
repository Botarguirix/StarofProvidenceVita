@echo off
rem Hace TU VPK personal de Star of Providence: el VPK publico con los datos de TU copia dentro. No descarga el juego.
rem Uso: arrastra la carpeta del juego sobre este archivo, o abrelo y pega la ruta.
setlocal
set "AQUI=%~dp0"
set "JUEGO=%~1"
if not defined JUEGO set /p "JUEGO=Ruta de la carpeta del juego (rama legacyrotp, version Linux): "
if not defined JUEGO goto fin
set "JUEGO=%JUEGO:"=%"
python -c "import sys; sys.exit(sys.version_info < (3, 8))" >nul 2>nul
if errorlevel 1 goto sinpython

set "OPC="
set "ARTE="
python -c "import PIL" >nul 2>nul
if errorlevel 1 (
  echo AVISO: sin Pillow no hay logros ni imagenes propias. Para tenerlos: python -m pip install pillow
  goto haz
)
set "OPC=--logros"
set "I=%AQUI%imagenes"
if exist "%I%\logo.png" if exist "%I%\carga.png" if exist "%I%\fondo.png" if exist "%I%\icono.png" if exist "%I%\arranque.png" set "ARTE=1"
if defined ARTE goto conarte
:haz
python "%AQUI%vpk_personal.py" "%JUEGO%" --vpk "%AQUI%vsvita.vpk" --vsconv "%AQUI%vsconv.exe" --salida "%AQUI%StarOfProvidence-personal.vpk" %OPC%
goto fin
:conarte
python "%AQUI%vpk_personal.py" "%JUEGO%" --vpk "%AQUI%vsvita.vpk" --vsconv "%AQUI%vsconv.exe" --salida "%AQUI%StarOfProvidence-personal.vpk" %OPC% --arte "%I%\logo.png" "%I%\carga.png" "%I%\fondo.png" "%I%\icono.png" "%I%\arranque.png"
goto fin
:sinpython
echo Hace falta Python 3 (python.org, marcando "Add to PATH"). Ver LEEME_PERSONAL.txt.
:fin
echo.
pause
