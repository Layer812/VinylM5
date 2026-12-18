@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PORT=%~1"
if "%PORT%"=="" set "PORT=COM16"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
set "PYTHONIOENCODING=utf-8"
set "PYTHONUTF8=1"
if not exist "%PY%" (echo STOP: PlatformIO Python missing. & exit /b 1)
if not exist "%PIO%" (echo STOP: PlatformIO missing. & exit /b 1)
if not exist "%ROOT%tools\flash_detected.py" (echo STOP: verified APP-only writer missing. & exit /b 1)
if not exist "%ROOT%tools\r20_existing_bin_app_only.py" (echo STOP: R20 APP-only checker missing. & exit /b 1)
if not exist "%ROOT%src\main.cpp" (echo STOP: R20 source missing. & exit /b 1)
if not exist "%ROOT%include\label_volume.hpp" (echo STOP: R20 volume persistence missing. & exit /b 1)
findstr /C:"VinylM5 VOL:" "%ROOT%src\main.cpp" >nul
if errorlevel 1 (echo STOP: R20 volume persistence missing. & exit /b 1)
pushd "%ROOT%" || exit /b 1
echo VinylM5 R20 MULTICHIP: BUILD then confirmed APP ONLY. PORT=%PORT%
echo Close any serial monitor. No erase_flash, bootloader, partitions, otadata, NVS or music writes.
"%PY%" tools\fetch_vgm_core.py
if errorlevel 1 (popd & echo STOP: FM source unavailable. NO FLASH. & exit /b 1)
"%PIO%" run -e vinylm5_vgm_work
if errorlevel 1 (popd & echo STOP: build failed. NO FLASH. & exit /b 1)
"%PY%" -c "from pathlib import Path; b=Path(r'.pio/build/vinylm5_vgm_work/firmware.bin').read_bytes(); assert b'VinylM5 VOL RESTORED:' in b and b'VinylM5 R20 VGM: source=' in b, 'R20 or volume persistence code absent from BIN'"
if errorlevel 1 (popd & echo STOP: built BIN lacks volume fix. NO FLASH. & exit /b 1)
"%PY%" tools\r20_existing_bin_app_only.py --port "%PORT%" --python "%PY%"
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
