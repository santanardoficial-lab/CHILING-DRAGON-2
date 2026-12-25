@echo off
cd /d "%~dp0"
cmake -S . -B build -A x64 || goto :e
cmake --build build --config Release --target ChillingDragon_VST3 ChillingDragon_Standalone --parallel || goto :e
echo.
echo LISTO: build\ChillingDragon_artefacts\Release\VST3
:e
pause
