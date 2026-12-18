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
if not exist "%ROOT%tools\r21_existing_bin_app_only.py" (echo STOP: verified APP writer missing. & exit /b 1)
findstr /C:"VinylM5 R22 FAT PDX SIBLING FIX1:" "%ROOT%src\music_flash.cpp" >nul
if errorlevel 1 (echo STOP: R22 FAT PDX companion fix absent. NO FLASH. & exit /b 1)
findstr /C:"VinylM5 R22 MDX:" "%ROOT%src\main.cpp" >nul
if errorlevel 1 (echo STOP: MDX integration not found. NO FLASH. & exit /b 1)
pushd "%ROOT%" || exit /b 1
echo VinylM5 R22 FAT PDX SIBLING FIX1: BUILD + verified APP ONLY. PORT=%PORT%
"%PY%" tools\fetch_vgm_core.py
if errorlevel 1 (popd & echo STOP: pinned FM sources unavailable. NO FLASH. & exit /b 1)
"%PY%" tools\fetch_mdx_core.py
if errorlevel 1 (popd & echo STOP: pinned MDX sources unavailable. NO FLASH. & exit /b 1)
"%PIO%" run -e vinylm5_vgm_work
if errorlevel 1 (popd & echo STOP: build failed. NO FLASH. & exit /b 1)
"%PY%" -c "from pathlib import Path; b=Path(r'.pio/build/vinylm5_vgm_work/firmware.bin').read_bytes(); assert all(x in b for x in (b'VinylM5 R22 MDX:',b'VinylM5 R22 FAT PDX SIBLING FIX1:',b'VinylM5 R21 MSM6258 FAST-PCM FIX2:',b'VinylM5 VOL RESTORED:')), 'Wrong or stale firmware'"
if errorlevel 1 (popd & echo STOP: required R22/R21 components absent. NO FLASH. & exit /b 1)
"%PY%" tools\r21_existing_bin_app_only.py --port "%PORT%" --python "%PY%"
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%
