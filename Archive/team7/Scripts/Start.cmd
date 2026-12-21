@echo off
setlocal
chcp 65001 >nul
set "ENTRY=%~dp0Scripts\Laptop.py"
if not exist "%ENTRY%" set "ENTRY=%~dp0Laptop.py"
where py.exe >nul 2>&1
if not errorlevel 1 (
  py -3 -c "import sys;sys.exit(int(sys.version_info < (3,10)))" >nul 2>&1
  if not errorlevel 1 goto launcher
)
python -c "import sys;sys.exit(int(sys.version_info < (3,10)))" >nul 2>&1
if errorlevel 1 goto needpython
python -X utf8 "%ENTRY%" %*
goto done
:launcher
py -3 -X utf8 "%ENTRY%" %*
goto done
:needpython
echo Install Python 3.11 or newer, then reopen Start.cmd
echo https://www.python.org/downloads/windows/
pause
exit /b 2
:done
set "RESULT=%ERRORLEVEL%"
if "%~1"=="" pause
exit /b %RESULT%
