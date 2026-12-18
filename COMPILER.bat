@echo off
rem Space Sonar 209 (NINE HANDS | DSP) : compilation locale Windows
rem Prerequis : Visual Studio 2022 (charge "Developpement Desktop en C++") et CMake 3.22 ou plus.
rem JUCE 8.0.15 est telecharge automatiquement au premier lancement.
rem Pour utiliser un JUCE deja present sur le PC :  COMPILER.bat "C:\chemin\vers\JUCE"
setlocal
cd /d "%~dp0"
set JUCE_OPT=
if not "%~1"=="" set JUCE_OPT=-DFETCHCONTENT_SOURCE_DIR_JUCE="%~1"
cmake -B build -G "Visual Studio 17 2022" -A x64 %JUCE_OPT% || goto :erreur
cmake --build build --config Release --parallel || goto :erreur
echo.
echo Done : build\SpaceSonar209_artefacts\Release\VST3\Space Sonar 209.vst3
echo Copiez ce dossier .vst3 dans C:\Program Files\Common Files\VST3 puis relancez le scan dans Reaper.
pause
exit /b 0
:erreur
echo.
echo ECHEC de la compilation : voir les messages ci-dessus.
pause
exit /b 1
