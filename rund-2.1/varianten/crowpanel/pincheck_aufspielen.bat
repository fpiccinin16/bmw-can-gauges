@echo off
REM Spielt den Pin-Check auf das CrowPanel 2.1" (ESP32-S3) - ohne Browser.
REM Voraussetzung: Python 3 installiert. Board per USB-C anschliessen, dann diese Datei doppelklicken.
setlocal
set "BIN=%~dp0pincheck_komplett.bin"
if not exist "%BIN%" set "BIN=%USERPROFILE%\Documents\bmw-f20-rund\pincheck_komplett.bin"
if not exist "%BIN%" set "BIN=%USERPROFILE%\OneDrive\Documents\bmw-f20-rund\pincheck_komplett.bin"
if not exist "%BIN%" set "BIN=%USERPROFILE%\OneDrive\Dokumente\bmw-f20-rund\pincheck_komplett.bin"
if not exist "%BIN%" set "BIN=%USERPROFILE%\Downloads\pincheck_komplett.bin"
if not exist "%BIN%" (
  echo.
  echo Die Datei pincheck_komplett.bin wurde nicht gefunden.
  echo Bitte diese .bat im Ordner Dokumente\bmw-f20-rund starten ^(dort liegt die .bin-Datei^).
  pause
  exit /b 1
)
echo Firmware: %BIN%
echo.
echo === esptool installieren / aktualisieren ===
py -m pip install --upgrade --quiet esptool
if errorlevel 1 (
  echo.
  echo Python wurde nicht gefunden. Bitte Python 3.12 von python.org installieren
  echo ^(beim Installieren "Add python.exe to PATH" anhaken^) und diese Datei nochmals starten.
  pause
  exit /b 1
)
echo.
echo === Firmware aufspielen (COM-Port wird automatisch gesucht) ===
py -m esptool --chip esp32s3 --baud 921600 write-flash 0x0 "%BIN%"
if errorlevel 1 (
  echo.
  echo Aufspielen hat nicht geklappt. Board in den Download-Modus bringen:
  echo BOOT gedrueckt halten, RESET kurz druecken, BOOT loslassen - dann diese Datei nochmals starten.
  pause
  exit /b 1
)
echo.
echo Fertig. RESET druecken. Dann mit LED oder Multimeter die Stecker-Pins pruefen ^(siehe README^).
pause
