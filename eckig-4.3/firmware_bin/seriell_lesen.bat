@echo off
REM Liest die serielle Ausgabe des Displays (40 s) und speichert sie in seriell_log.txt.
setlocal
cd /d "%~dp0"
set "PY="
py -c "import sys" >nul 2>&1 && set "PY=py"
if not defined PY python -c "import sys" >nul 2>&1 && set "PY=python"
if not defined PY python3 -c "import sys" >nul 2>&1 && set "PY=python3"
if not defined PY if exist "%USERPROFILE%\.platformio\penv\Scripts\python.exe" set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not defined PY (
  echo Kein Python gefunden. Bitte zuerst aufspielen.bat verwenden oder Python installieren.
  pause
  exit /b 1
)
"%PY%" -m pip install --quiet pyserial >nul 2>&1
"%PY%" "%~dp0seriell_lesen.py"
pause
