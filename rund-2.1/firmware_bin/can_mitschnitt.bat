@echo off
REM CAN-Mitschnitt vom runden Display (nur mitlesen) -> CSV in diesem Ordner
cd /d "%~dp0"
set "PY="
if exist "%LOCALAPPDATA%\Programs\Python\Python312\python.exe" set "PY=%LOCALAPPDATA%\Programs\Python\Python312\python.exe"
if not defined PY where py >nul 2>nul && set "PY=py"
if not defined PY where python >nul 2>nul && set "PY=python"
if not defined PY (
  echo Python nicht gefunden.
  pause
  exit /b 1
)
"%PY%" -m pip install -q pyserial >nul 2>nul
"%PY%" can_mitschnitt.py %*
pause
