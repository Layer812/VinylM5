@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PORT=%~1"
if "%PORT%"=="" set "PORT=COM16"
if not exist "%ROOT%RUN_VINYLM5_R23_YM3526_YM2612_NOISE_FIX1_APP_ONLY_COM16.cmd" (
  echo STOP: R23 runner missing. NO FLASH.
  exit /b 1
)
if not exist "%ROOT%include\vgm_pcm_bank.hpp" (
  echo STOP: PCM bank header missing. NO FLASH.
  exit /b 1
)
findstr /C:"bool msmBlock(" "%ROOT%include\vgm_pcm_bank.hpp" >nul
if errorlevel 1 (
  echo STOP: R23 MSM6258 fast PCM header still missing. NO FLASH.
  exit /b 1
)
echo VinylM5 R23 BUILD FIX1: restored MSM6258 block ID helper. APP ONLY.
call "%ROOT%RUN_VINYLM5_R23_YM3526_YM2612_NOISE_FIX1_APP_ONLY_COM16.cmd" "%PORT%"
exit /b %ERRORLEVEL%
