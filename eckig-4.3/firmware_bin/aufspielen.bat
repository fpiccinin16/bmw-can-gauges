@echo off
REM Spielt eine fertige Firmware auf das Waveshare ESP32-S3-Touch-LCD-4.3B - ohne PlatformIO.
REM Voraussetzung: Python 3. Board per USB-C anschliessen, dann diese Datei doppelklicken.
setlocal
cd /d "%~dp0"
echo.
echo  BMW CAN-Display (4.3") - Firmware aufspielen
echo  ============================================
echo   1 = Demo           (Schreibtisch-Test, simulierte Werte, Kachel-Design)
echo   2 = Demo Pixel     (Schreibtisch-Test, simulierte Werte, Pixel-Design)
echo   3 = E90            (im Auto, CAN nur mithoeren, Kachel-Design)
echo   4 = E90 Pixel      (im Auto, CAN nur mithoeren, Pixel-Design)
echo.
set /p WAHL=Auswahl (1-4): 
if "%WAHL%"=="1" set "BIN=bmw_display_demo.bin"
if "%WAHL%"=="2" set "BIN=bmw_display_demo_pixel.bin"
if "%WAHL%"=="3" set "BIN=bmw_display_e90.bin"
if "%WAHL%"=="4" set "BIN=bmw_display_e90_pixel.bin"
if not defined BIN (
  echo Ungueltige Auswahl.
  pause
  exit /b 1
)
if not exist "%BIN%" (
  echo Die Datei %BIN% fehlt. Diese .bat im Ordner firmware_bin starten.
  pause
  exit /b 1
)
echo.
echo === Python suchen ===
set "PY="
py -c "import sys" >nul 2>&1 && set "PY=py"
if not defined PY python -c "import sys" >nul 2>&1 && set "PY=python"
if not defined PY python3 -c "import sys" >nul 2>&1 && set "PY=python3"
if not defined PY if exist "%USERPROFILE%\.platformio\penv\Scripts\python.exe" set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not defined PY (
  echo.
  echo Kein Python gefunden.
  echo Variante A: Python 3.12 von python.org installieren ^(beim Installieren
  echo             "Add python.exe to PATH" anhaken^) und diese Datei nochmals starten.
  echo Variante B ohne Installation: im Chrome/Edge https://web.esphome.io oeffnen,
  echo             Connect, Port waehlen, Install, die .bin-Datei waehlen.
  pause
  exit /b 1
)
echo Gefunden: %PY%
echo.
echo === esptool installieren / aktualisieren ===
"%PY%" -m pip install --upgrade --quiet esptool
if errorlevel 1 (
  echo esptool konnte nicht installiert werden ^(Internet?^).
  pause
  exit /b 1
)
echo.
echo === %BIN% aufspielen (COM-Port wird automatisch gesucht) ===
"%PY%" -m esptool --chip esp32s3 --baud 921600 write-flash 0x0 "%BIN%"
if errorlevel 1 (
  echo.
  echo Aufspielen hat nicht geklappt. Board in den Download-Modus bringen:
  echo BOOT gedrueckt halten, RESET kurz druecken, BOOT loslassen - dann nochmals starten.
  pause
  exit /b 1
)
echo.
echo Fertig. Jetzt die RESET-Taste am Board druecken.
pause
