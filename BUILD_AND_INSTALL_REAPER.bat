@echo off
setlocal
where cmake >nul 2>nul || (echo CMake not found. Install CMake 3.22+ & pause & exit /b 1)
where git >nul 2>nul || (echo Git not found. Install Git for Windows & pause & exit /b 1)
cmake -S . -B build -A x64
if errorlevel 1 goto failed
cmake --build build --config Release
if errorlevel 1 goto failed
set "SRC=build\AscheregenIronVox_artefacts\Release\VST3\Ascheregen - Iron Vox.vst3"
set "DST=%ProgramFiles%\Common Files\VST3\Ascheregen - Iron Vox.vst3"
if not exist "%SRC%" (
  echo Build completed but expected VST3 folder was not found:
  echo %SRC%
  pause
  exit /b 1
)
if not exist "%ProgramFiles%\Common Files\VST3" mkdir "%ProgramFiles%\Common Files\VST3"
xcopy "%SRC%" "%DST%\" /E /I /Y
if errorlevel 1 goto failed
echo.
echo Installed. Restart REAPER and rescan VST3 plugins.
pause
exit /b 0
:failed
echo.
echo Build or install failed. Read the error messages above.
pause
exit /b 1
