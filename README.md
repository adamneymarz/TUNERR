# TUNERR (Stage 1 build)

VST3 for FL Studio (Windows). Two variants build from the same code:
- **TUNERR** (instrument): plays the built-in synth, runs it through Beat FX + Mix & Master.
- **TUNERR FX** (effect): processes audio from a mixer insert.

## Get the .vst3 without installing anything (GitHub does the build)
1. Create a free GitHub account, make a new repo, upload everything in this folder
   (including the hidden `.github` folder), or use git:
   `git init && git add . && git commit -m init && git branch -M main && git remote add origin <url> && git push -u origin main`
2. Open the repo's **Actions** tab, wait for "Build TUNERR VST3" to go green (~10-15 min first time).
3. Open the run, download the artifact `TUNERR-instrument-VST3` (and/or `TUNERR-effect-VST3`), unzip.
4. Copy the `.vst3` folder into `C:\Program Files\Common Files\VST3\`.
5. FL Studio: Options > Manage plugins > "Find installed plugins" (verify scanning on). Add via the plugin database > Installed > Generators (or Effects).

## Build locally instead
Install Visual Studio 2022 (C++ workload) + CMake, then:
    cmake -B build -A x64            (add -DTUNERR_EFFECT=ON for the FX build)
    cmake --build build --config Release
Output: build/TUNERR_artefacts/Release/VST3/

## What exists
Mix & Master: real FFT spectrum, peak/RMS meters, clip detection, stereo width, HPF, 3-band EQ,
compressor, saturation, stereo width, output gain, limiter, bypass A/B, rule-based suggestions with Apply.
Sound Design: 8-voice synth (2 detuned PolyBLEP oscillators, 4 waveforms, filter, ADSR), on-screen keyboard, MIDI.
Beat FX: delay, reverb, bit crusher.
NOT built yet: LUFS/true peak, wavetables, LFOs/mod matrix, synth FX chain, chopper, reverse, stutter,
presets, UI sounds, settings page.

This code has not been compiled by its author. If the Actions build fails, copy the red error log back to Claude.
