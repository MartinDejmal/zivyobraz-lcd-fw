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

rem --- pioarduino jadro (jednou) -------------------------------------------------
rem Platforma pioarduino si pri buildu instaluje do .platformio\penv vlastni jadro
rem PlatformIO 6.1.18. Kdyz bezi build pres pio.exe z tehoz prostredi, Windows ho
rem nedovoli prepsat a build skonci "Failed to install Python dependencies".
rem Po nepovedenem pokusu muze navic chybet certifi a pio.exe pak vubec nenajede.
rem Proto se jadro zkontroluje a pripadne doinstaluje pres python.exe predem.
rem Pozor: zadne bloky se zavorkami - zavorka v textu by blok v cmd ukoncila.
set "PENV_PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%PENV_PY%" goto penv_done
"%PENV_PY%" -c "import sys, platformio, certifi, charset_normalizer, platformio.package.download; sys.exit(0 if platformio.__version__=='6.1.18' else 1)" >nul 2>nul
if not errorlevel 1 goto penv_done
echo Instaluji / opravuji jadro PlatformIO pro pioarduino 6.1.18 ...
echo Pokud to selze, zavri VS Code a spust build znovu.
rem --force-reinstall: po nepovedenem pokusu muze zustat zaznam "nainstalovano",
rem i kdyz soubory chybi - pip by pak napsal "already satisfied" a nic neopravil.
"%PENV_PY%" -m pip install --force-reinstall "platformio @ https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.1.18.zip" certifi charset-normalizer
if errorlevel 1 echo *** Oprava jadra selhala - posli prosim vypis vyse ***
echo.
:penv_done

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
