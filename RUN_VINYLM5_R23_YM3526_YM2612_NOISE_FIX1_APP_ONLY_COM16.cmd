@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PORT=%~1"
if "%PORT%"=="" set "PORT=COM16"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%PY%" (echo STOP: PlatformIO Python missing. NO FLASH. & exit /b 1)
if not exist "%ROOT%RUN_VINYLM5_R22_YM2612_FM_FIX1_APP_ONLY_COM16.cmd" (echo STOP: R22 verified APP-only runner missing. NO FLASH. & exit /b 1)
findstr /C:"VinylM5 R23 YM3526+PSG MIX:" "%ROOT%src\main.cpp" >nul
if errorlevel 1 (echo STOP: R23 audio scheduling update absent. NO FLASH. & exit /b 1)
findstr /C:"YM3526 (OPL)" "%ROOT%include\vgm_player.hpp" >nul
if errorlevel 1 (echo STOP: R23 OPL chip support absent. NO FLASH. & exit /b 1)
findstr /C:"if(hasPsg_ && hasFm_) mix/=8;" "%ROOT%include\vgm_player.hpp" >nul
if errorlevel 1 (echo STOP: R23 dual-chip mix correction absent. NO FLASH. & exit /b 1)
findstr /C:"case FmChip::YM3526:type=CHIP_YM3812;" "%ROOT%src\vgm_fm.cpp" >nul
if errorlevel 1 (echo STOP: R23 OPL FM bridge absent. NO FLASH. & exit /b 1)
call "%ROOT%RUN_VINYLM5_R22_YM2612_FM_FIX1_APP_ONLY_COM16.cmd" "%PORT%"
if errorlevel 1 (echo STOP: build or verified APP-only flash failed. & exit /b 1)
exit /b 0
