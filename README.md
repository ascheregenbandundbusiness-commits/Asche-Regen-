# ASCHEREGEN – IRON VOX (Reaper VST3 starter)
Version 0.2.0 | Windows 10 x64 | JUCE 8 / C++17

This is a JUCE source project for a VST3 and Standalone plugin. It is not a precompiled
Windows installer or a verified commercial release.

## Included working processing
- Input/output gain with smoothing
- High-pass filter and broad low-body / presence / air EQ
- Single-band compressor with attack, release, threshold and ratio
- Saturation
- Algorithmic reverb
- Tempo-independent delay with feedback and mix
- Basic high-frequency de-esser
- Peak soft-clipping limiter
- Input/output peak meters
- Parameter automation and DAW state recall
- Dark industrial red-accent UI inspired by the supplied concept

## Important limitations
- Pitch Amount and Retune Speed are reserved controls only. Pitch correction is not
  implemented in this build. The interface marks this explicitly.
- The limiter is a soft clipper, not a certified true-peak limiter.
- Compressor is a simple feed-forward design; no sidechain, oversampling or multiband
  processing yet. EQ is a fixed four-band tone-shaping section, not a fully parametric EQ.
- UI is a functional first implementation and does not yet reproduce every graphic detail
  in the supplied reference.
- It has not been compiled or validated in a local REAPER installation in this environment.

## Build on Windows 10
Install:
1. Visual Studio 2022 (workload: Desktop development with C++)
2. CMake 3.22 or newer
3. Git
4. Internet access for the first CMake configure (JUCE is fetched from GitHub)

Then double-click `BUILD_AND_INSTALL_REAPER.bat` or run from a Developer Command Prompt.
The script configures x64 Release, builds the VST3, and copies it into the standard
system VST3 folder. Administrator permission may be needed for the copy step.

Manual build:
```bat
cmake -S . -B build -A x64
cmake --build build --config Release
```

Expected output:
`build\AscheregenIronVox_artefacts\Release\VST3\Ascheregen - Iron Vox.vst3`

REAPER:
- Open REAPER > Options > Preferences > Plug-ins > VST
- Confirm `C:\Program Files\Common Files\VST3` is in the scan paths
- Click Re-scan, then search FX browser for "Ascheregen" or "Iron Vox"

## Logic Pro
Logic Pro is macOS-only. A separate AU build must be compiled on macOS; this Windows
project intentionally targets VST3 and Standalone.

## Development roadmap
1. Pitch detection + scale-aware correction with formant preservation and latency reporting.
2. True-peak limiter with oversampling and stereo linking.
3. Parametric EQ, multiband compressor, gate/expander, parallel paths.
4. Preset browser, A/B compare, analyzer and full custom skin.
5. Audio QA in REAPER at common sample rates and buffer sizes.


## Build without installing Visual Studio or CMake locally

A GitHub Actions workflow is included at `.github/workflows/build-windows.yml`.
GitHub's hosted Windows runner performs the compilation in the cloud.

1. Create a free GitHub account and a new repository.
2. Upload the contents of this project ZIP to that repository (the `.github` folder must be included).
3. Open the repository's **Actions** tab.
4. Select **Build IRON VOX for Windows**, then **Run workflow** (or wait for the first push build).
5. When the run finishes successfully, open the run and download the artifact named
   `Ascheregen-Iron-Vox-Windows-VST3`.
6. Extract the downloaded artifact. Copy `Ascheregen - Iron Vox.vst3` into:
   `C:\\Program Files\\Common Files\\VST3`
7. Restart REAPER and rescan VST3 plugins.

This avoids installing Visual Studio and CMake on your own PC. It does require GitHub
and an internet connection. The project still needs to compile on the hosted runner;
this ZIP itself does not contain a precompiled Windows binary.
