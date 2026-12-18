@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
set "PIO=%USERPROFILE%\.platformio\penv\Scripts\pio.exe"
if not exist "%PY%" (echo STOP: PlatformIO Python not installed. NO FLASH. & exit /b 1)
if not exist "%PIO%" (echo STOP: PlatformIO missing. NO FLASH. & exit /b 1)
pushd "%ROOT%" || exit /b 1
echo VinylM5 R23: build only. Never writes device flash.
"%PY%" tools\fetch_vgm_core.py
if errorlevel 1 (popd & exit /b 1)
"%PY%" tools\fetch_mdx_core.py
if errorlevel 1 (popd & exit /b 1)
"%PY%" tools\ym2612_fm_fix.py
if errorlevel 1 (popd & exit /b 1)
"%PIO%" run -e vinylm5_vgm_work
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
