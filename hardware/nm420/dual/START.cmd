@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" py -3 -m venv .venv
if not exist ".venv\Scripts\python.exe" goto fail
.venv\Scripts\python.exe -c "import esptool, serial" 2>nul || .venv\Scripts\python.exe -m pip install esptool==4.8.1 pyserial==3.5
if errorlevel 1 goto fail
.venv\Scripts\python.exe flash.py
goto done
:fail
echo Install Python 3.11 or 3.12 with py launcher. Internet required for setup.
:done
pause
