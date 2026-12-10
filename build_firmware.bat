@echo off
setlocal EnableDelayedExpansion
rem ============================================================================
rem  Zivy obraz LCD - generovani BIN souboru pro vybranou desku
rem
rem  Seznam desek se nacita z platformio.ini ([env:...]), takze nova deska
rem  se v nabidce objevi sama. Vysledek: firmware\<deska>\
rem    *.bin        jen aplikace (OTA / webova aktualizace)
rem    *_full.bin   vse v jednom, nahrava se na adresu 0x0
rem
rem  Bez nabidky:  build_firmware.bat LaskaKit-ESPD-35   (nebo ALL)
rem ============================================================================
cd /d "%~dp0"

rem --- najit PlatformIO (PATH, nebo instalace z VS Code) ----------------------
set "PIO=pio"
where pio >nul 2>nul
if errorlevel 1 (
  if exist "%USERPROFILE%\.platformio\penv\Scripts\pio.exe" (
    set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
  ) else (
    echo PlatformIO nenalezeno.
    echo Nainstaluj PlatformIO IDE do VS Code nebo PlatformIO Core ^(pip install platformio^).
    pause
    exit /b 1
  )
)

rem --- nacist desky z platformio.ini -------------------------------------------
set COUNT=0
for /f "tokens=2 delims=:]" %%E in ('findstr /r /c:"^\[env:" platformio.ini') do (
  set /a COUNT+=1
  set "ENV_!COUNT!=%%E"
)
if %COUNT%==0 (
  echo V platformio.ini nejsou zadne desky [env:...].
  pause
  exit /b 1
)

rem --- deska z parametru -------------------------------------------------------
if not "%~1"=="" (
  if /i "%~1"=="ALL" goto build_all
  set "SELECTED=%~1"
  goto build_one
)

rem --- nabidka -----------------------------------------------------------------
:menu
cls
echo ==============================================
echo   Zivy obraz LCD - vytvoreni BIN souboru
echo ==============================================
echo.
for /l %%I in (1,1,%COUNT%) do echo   %%I^) !ENV_%%I!
echo.
echo   A^) Vsechny desky
echo   Q^) Konec
echo.
set "CHOICE="
set /p "CHOICE=Vyber desku (cislo): "
if not defined CHOICE goto menu
if /i "%CHOICE%"=="Q" exit /b 0
if /i "%CHOICE%"=="A" goto build_all

set "SELECTED="
for /l %%I in (1,1,%COUNT%) do if "%CHOICE%"=="%%I" set "SELECTED=!ENV_%%I!"
if not defined SELECTED (
  echo Neplatna volba: %CHOICE%
  timeout /t 2 >nul
  goto menu
)

:build_one
echo.
echo === Build: %SELECTED% ===
echo.
"%PIO%" run -e "%SELECTED%"
if errorlevel 1 goto failed
echo.
echo Hotovo. Soubory jsou ve slozce:
echo   %CD%\firmware\%SELECTED%\
dir /b "firmware\%SELECTED%"
if exist "firmware\%SELECTED%" start "" explorer "firmware\%SELECTED%"
goto end

:build_all
echo.
echo === Build: vsechny desky ===
echo.
"%PIO%" run
if errorlevel 1 goto failed
echo.
echo Hotovo. Soubory jsou ve slozce:
echo   %CD%\firmware\
if exist "firmware" start "" explorer "firmware"
goto end

:failed
echo.
echo *** BUILD SE NEPOVEDL - viz chyby vyse ***
pause
exit /b 1

:end
echo.
pause
exit /b 0
