@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PORT=%~1"
if "%PORT%"=="" set "PORT=COM16"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%PY%" (echo STOP: PlatformIO Python not found. NO FLASH. & exit /b 1)
if not exist "%ROOT%RUN_VINYLM5_R22_MDX_PDX_APP_ONLY_COM16.cmd" (echo STOP: R22 verified APP-only runner missing. NO FLASH. & exit /b 1)
if not exist "%ROOT%tools\ym2612_fm_fix.py" (echo STOP: YM2612 source patch missing. NO FLASH. & exit /b 1)
pushd "%ROOT%" || exit /b 1
echo VinylM5 R22 YM2612 FM FIX1: keep USB, artwork, volume, YM2151 and MDX unchanged.
"%PY%" tools\fetch_vgm_core.py
if errorlevel 1 (popd & echo STOP: pinned FM core unavailable. NO FLASH. & exit /b 1)
"%PY%" tools\ym2612_fm_fix.py
if errorlevel 1 (popd & echo STOP: pinned FM patch failed. NO FLASH. & exit /b 1)
popd
call "%ROOT%RUN_VINYLM5_R22_MDX_PDX_APP_ONLY_COM16.cmd" "%PORT%"
exit /b %ERRORLEVEL%
