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

if not exist "%ROOT%tools\r21_existing_bin_app_only.py" (echo STOP: verified APP-only writer missing. & exit /b 1)

if not exist "%ROOT%tools\flash_detected.py" (echo STOP: flash detection helper missing. & exit /b 1)

if not exist "%ROOT%src\main.cpp" (echo STOP: VinylM5 sources missing. & exit /b 1)

findstr /C:"VinylM5 R21 WDT FIX1" "%ROOT%src\main.cpp" >nul

if errorlevel 1 (echo STOP: R21 FIX1 code absent. & exit /b 1)
findstr /C:"VinylM5 R21 MSM6258 FAST-PCM FIX2" "%ROOT%src\main.cpp" >nul
if errorlevel 1 (echo STOP: R21 FAST-PCM FIX2 code absent. NO FLASH. & exit /b 1)

pushd "%ROOT%" || exit /b 1

echo VinylM5 R21 FAST-PCM FIX2: BUILD + live verified APP ONLY. PORT=%PORT%

echo No partition, NVS, FAT16 music, bootloader, OTA selector or total flash erase.

"%PY%" tools\fetch_vgm_core.py

if errorlevel 1 (popd & echo STOP: FM source unavailable. NO FLASH. & exit /b 1)

"%PIO%" run -e vinylm5_vgm_work

if errorlevel 1 (popd & echo STOP: build failed. NO FLASH. & exit /b 1)

"%PY%" -c "from pathlib import Path; b=Path(r'.pio/build/vinylm5_vgm_work/firmware.bin').read_bytes(); assert b'VinylM5 R21 WDT FIX1:' in b and b'VinylM5 R21 VGM: source=' in b and b'VinylM5 VOL RESTORED:' in b and b'VinylM5 R21 MSM6258 FAST-PCM FIX2:' in b, 'Required R21 FIX2, WDT/PCM and volume persistence code absent from firmware'"

if errorlevel 1 (popd & echo STOP: wrong or stale firmware. NO FLASH. & exit /b 1)

"%PY%" tools\r21_existing_bin_app_only.py --port "%PORT%" --python "%PY%"

set "RC=%ERRORLEVEL%"

popd

exit /b %RC%

