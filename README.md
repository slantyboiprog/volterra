# Volterra

JUCE 7 synth plugin (VST3, AU on macOS, Standalone): Prophet-5 / Jupiter-8 / Juno-106 faceplates on one shared engine, plus a tape-saturation unit.

## Build
Needs CMake 3.22+, a C++17 compiler, and internet on first configure (JUCE 7.0.12 is fetched).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Outputs land under `build/Volterra_artefacts/` (VST3 / Standalone, AU on macOS).
Copy the `.vst3` into your VST3 folder (Windows: `C:\Program Files\Common Files\VST3`, macOS: `~/Library/Audio/Plug-Ins/VST3`, Linux: `~/.vst3`).

On Linux you also need: libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libgl1-mesa-dev.

## UI
See Volterra.md. Drag knobs/sliders vertically, double-click a knob to reset, click buttons/switches/keys.
