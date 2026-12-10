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
rem Platforma pioarduino chce v .platformio\penv sve jadro PlatformIO 6.1.18 a sve
rem verze balicku. Kdyz je tam jine (napr. 6.2.0 z VS Code), meni je behem buildu -
rem jenze to bezi pres pio.exe z tehoz prostredi a Windows zamcene soubory prepsat
rem nedovoli: build spadne a balicky zustanou napul (napr. chybi certifi).
rem Proto vse nainstalujeme predem pres python.exe, dokud pio.exe nebezi.
rem Vypis se uklada do penv_repair.log.
rem Pozor: zadne bloky se zavorkami - zavorka v textu by blok v cmd ukoncila.
set "PENV_PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
set "PENV_LOG=%~dp0penv_repair.log"
if not exist "%PENV_PY%" goto penv_done
"%PENV_PY%" -c "import sys, platformio, certifi, charset_normalizer, urllib3, platformio.package.download; sys.exit(0 if platformio.__version__=='6.1.18' and urllib3.__version__.split('.')[0]=='1' else 1)" >nul 2>nul
if not errorlevel 1 goto penv_done
echo.
echo Pripravuji prostredi PlatformIO pro pioarduino - jen poprve, chvili to trva...
"%PENV_PY%" -m pip install "platformio @ https://github.com/pioarduino/platformio-core/archive/refs/tags/v6.1.18.zip" "pyyaml>=6.0.2" "rich-click>=1.8.6" "zopfli>=0.2.2" "intelhex>=2.3.0" "rich>=14.0.0" "urllib3<2" "cryptography>=45.0.3" "certifi>=2025.8.3" "ecdsa>=0.19.1" "bitstring>=4.3.1" "reedsolo>=1.5.3,<1.8" "esp-idf-size>=2.0.0" "esp-coredump>=1.14.0" charset-normalizer > "%PENV_LOG%" 2>&1
set "PENV_RC=%errorlevel%"
type "%PENV_LOG%"
echo.
if "%PENV_RC%"=="0" echo Prostredi pripraveno.
if not "%PENV_RC%"=="0" echo *** Priprava prostredi selhala - vypis je v penv_repair.log ***
echo Pokracuj libovolnou klavesou.
pause >nul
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
