@echo off
setlocal

set "CLI=E:\arduino\cli\arduino-cli_1.5.2-rc.1_Windows_64bit\arduino-cli.exe"
set "SKETCH_DIR=%~dp0."
set "BUILD_DIR=%~dp0build"
set "FQBN=arduino:avr:uno"
set "ACTION=%~1"
set "PORT=%~2"

if not exist "%CLI%" (
  set "CLI=C:\arduino_cli\arduino-cli_1.5.2-rc.1_Windows_64bit\arduino-cli.exe"
)

if not exist "%CLI%" (
  echo Arduino CLI not found: "%CLI%"
  exit /b 1
)

if "%ACTION%"=="" set "ACTION=build"

if /i "%ACTION%"=="build" goto build
if /i "%ACTION%"=="upload" goto upload
if /i "%ACTION%"=="monitor" goto monitor
if /i "%ACTION%"=="clean" goto clean

echo Usage: %~nx0 [build^|upload COMx^|monitor COMx^|clean]
exit /b 2

:build
"%CLI%" compile --fqbn "%FQBN%" --output-dir "%BUILD_DIR%" "%SKETCH_DIR%"
exit /b %errorlevel%

:upload
if "%PORT%"=="" (
  echo Usage: %~nx0 upload COMx
  exit /b 2
)
call :compile
if errorlevel 1 exit /b %errorlevel%
"%CLI%" upload -p "%PORT%" --fqbn "%FQBN%" --input-dir "%BUILD_DIR%" "%SKETCH_DIR%"
exit /b %errorlevel%

:monitor
if "%PORT%"=="" (
  echo Usage: %~nx0 monitor COMx
  exit /b 2
)
"%CLI%" monitor -p "%PORT%" --fqbn "%FQBN%" -c baudrate=9600
exit /b %errorlevel%

:clean
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
exit /b %errorlevel%

:compile
"%CLI%" compile --fqbn "%FQBN%" --output-dir "%BUILD_DIR%" "%SKETCH_DIR%"
exit /b %errorlevel%
