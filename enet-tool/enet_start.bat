@echo off
REM Menü für bmw_enet.py – BMW F20 über ENET-Kabel auslesen (nur lesen)
cd /d "%~dp0"
REM Python suchen (zuerst die normale Installation, dann py/python)
set "PY="
if exist "%LOCALAPPDATA%\Programs\Python\Python312\python.exe" set "PY=%LOCALAPPDATA%\Programs\Python\Python312\python.exe"
if not defined PY where py >nul 2>nul && set "PY=py"
if not defined PY where python >nul 2>nul && set "PY=python"
if not defined PY (
  echo Python nicht gefunden. Bitte Python 3 installieren.
  pause
  exit /b 1
)
echo Verbindung: ENET-Kabel ODER WLAN des MHD-Adapters ^(MHD_...^), Zuendung an, 30-60 s warten.
:menu
echo.
echo ================= BMW ENET =================
echo  1  Auto suchen (VIN, IP)
echo  2  Steuergeraete auflisten
echo  3  Fehlerspeicher DME lesen
echo  4  Fehlerspeicher ALLE Steuergeraete (23), speichert fehlerspeicher_DATUM.txt
echo  5  DID-Scan DME (Bereich eingeben)
echo  6  Messwerte loggen (werte_vorlage.csv)
echo  7  Getriebe/VTG: Steuergeraete-Liste + Scan Getriebe (EGS), ca. 5 min
echo  0  Ende
echo ============================================
set /p W=Auswahl: 
if "%W%"=="1" "%PY%" bmw_enet.py suchen
if "%W%"=="2" "%PY%" bmw_enet.py steuergeraete
if "%W%"=="3" "%PY%" bmw_enet.py fehler --sg 12
if "%W%"=="4" "%PY%" bmw_enet.py fehler --sg 01 06 10 12 17 18 19 1C 29 30 35 37 3F 40 5E 5F 60 61 63 67 72 78 86 --ausgabe fehlerspeicher_%DATE:~-4%%DATE:~3,2%%DATE:~0,2%.txt
if "%W%"=="5" (
  set /p VON=Von DID hex, z. B. 4000: 
  set /p BIS=Bis DID hex, z. B. 4FFF: 
  call "%PY%" bmw_enet.py did-scan --sg 12 --von %%VON%% --bis %%BIS%%
)
if "%W%"=="6" "%PY%" bmw_enet.py loggen --sg 12 --liste werte_vorlage.csv
if "%W%"=="7" (
  call "%PY%" bmw_enet.py steuergeraete --ausgabe steuergeraete.csv
  call "%PY%" bmw_enet.py did-scan --sg 18 --von 4000 --bis 4FFF --ausgabe scan_egs_4000_4FFF.csv
  call "%PY%" bmw_enet.py did-scan --sg 18 --von D000 --bis DFFF --ausgabe scan_egs_D000_DFFF.csv
)
if "%W%"=="0" exit /b 0
goto menu
