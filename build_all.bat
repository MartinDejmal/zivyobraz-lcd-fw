@echo off
rem Build firmware for all boards. Output: firmware\<board>\
rem Single board:  build_all.bat LaskaKit-ESPD-35
cd /d "%~dp0"
if "%~1"=="" (
  pio run
) else (
  pio run -e %1
)
if errorlevel 1 (
  echo.
  echo BUILD FAILED
  pause
  exit /b 1
)
echo.
echo Hotovo - BIN soubory jsou ve slozce firmware\
pause
