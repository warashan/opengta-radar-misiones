@echo off
setlocal DisableDelayedExpansion
set "base=%~dp0"
setlocal EnableDelayedExpansion
set "cfg=!base!carpeta-gta.txt"
set "runner=!base!gasm\gasm-run.exe"
set "wasm=!base!opengta.wasm"
if not exist "!runner!" goto incomplete
if not exist "!wasm!" goto incomplete
set "asset="
if exist "!cfg!" set /p "asset="<"!cfg!"
call :check
if not errorlevel 1 goto launch

:choose
echo(
echo Indica la carpeta de tu copia de GTA para Windows.
echo Debe contener GTADATA y WINO, o los archivos data1.cab y data2.cab.
echo Puedes pegar la ruta desde el Explorador. Pulsa Enter sin texto para salir.
set "asset="
set /p "asset=Carpeta de GTA: "
if not defined asset exit /b 1
call :check
if errorlevel 1 (
    echo No se encontraron los archivos esperados en esa carpeta.
    goto choose
)
>"!cfg!" echo(!asset!
if errorlevel 1 echo No se pudo guardar la ruta. Podras jugar de todos modos.

:launch
if "!OPENGTA_SMOKE_TEST!"=="1" (
    "!runner!" "!wasm!" --asset-dir "!asset!\." --param minimap=1 --param quickstate=1 --headless 120
    exit /b !errorlevel!
)
"!runner!" "!wasm!" --asset-dir "!asset!\." --param minimap=1 --param quickstate=1 --storage-id opengta-radar-misiones
if not errorlevel 1 exit /b 0
echo(
echo OpenGTA no pudo iniciarse o se cerro con un error.
echo Revisa el mensaje de arriba y la guia LEEME.md.
pause
exit /b 1

:check
if not defined asset exit /b 1
set "asset=!asset:"=!"
if not defined asset exit /b 1
rem Accept absolute Windows paths only. Paths are always passed as data.
if not "!asset:~1,2!"==":\" if not "!asset:~0,2!"=="\\" exit /b 1
if exist "!asset!\GTADATA\MISSION.INI" if exist "!asset!\WINO\Grand Theft Auto.exe" exit /b 0
if exist "!asset!\data1.cab" if exist "!asset!\data2.cab" exit /b 0
exit /b 1

:incomplete
echo Faltan archivos del mod. Extrae el ZIP completo antes de abrir Jugar.cmd.
if not "!OPENGTA_SMOKE_TEST!"=="1" pause
exit /b 1
