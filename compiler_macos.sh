#!/bin/bash
# Space Sonar 209 (NINE HANDS | DSP) : compilation locale macOS (binaire universel Apple Silicon + Intel)
# Prerequis : Xcode et CMake 3.22 ou plus. JUCE 8.0.15 est telecharge automatiquement.
# JUCE deja present : ./compiler_macos.sh /chemin/vers/JUCE
set -e
cd "$(dirname "$0")"
OPT=""; [ -n "$1" ] && OPT="-DFETCHCONTENT_SOURCE_DIR_JUCE=$1"
cmake -B build -G Xcode $OPT
cmake --build build --config Release --parallel -- -quiet
echo "Done : build/SpaceSonar209_artefacts/Release/VST3/Space Sonar 209.vst3"
echo "A copier dans ~/Library/Audio/Plug-Ins/VST3"
