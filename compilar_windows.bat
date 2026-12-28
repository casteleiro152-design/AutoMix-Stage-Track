@echo off
echo =========================================================
echo  Compilando AutoMix Stage Suite (Track + Master VST3 x64)
echo =========================================================
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 exit /b %errorlevel%
cmake --build build --config Release --target AutoMixStageTrack_VST3 AutoMixStageMaster_VST3 --parallel
if %errorlevel% neq 0 exit /b %errorlevel%
echo.
echo Compilacion exitosa!
echo 1) build\AutoMixStageTrack_artefacts\Release\VST3\AutoMix Stage Track.vst3
echo 2) build\AutoMixStageMaster_artefacts\Release\VST3\AutoMix Stage Master.vst3
pause
