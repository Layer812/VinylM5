@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
if not exist "%PY%" (echo STOP: PlatformIO Python missing. & exit /b 1)
if not exist "%PIO%" (echo STOP: PlatformIO missing. & exit /b 1)
pushd "%ROOT%" || exit /b 1
echo VinylM5 R21: BUILD ONLY, no device access and no Flash writes.
"%PY%" tools\fetch_vgm_core.py
if errorlevel 1 (popd & exit /b 1)
"%PIO%" run -e vinylm5_vgm_work
if errorlevel 1 (popd & exit /b 1)
"%PY%" -c "from pathlib import Path; b=Path(r'.pio/build/vinylm5_vgm_work/firmware.bin').read_bytes(); assert b'VinylM5 R21 VGM: source=' in b and b'VinylM5 VOL RESTORED:' in b, 'R21 or persistent volume code missing from BIN'"
if errorlevel 1 (popd & exit /b 1)
echo PASS: R21 built. APP not flashed.
popd
