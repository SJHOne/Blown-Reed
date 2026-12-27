# Blown Reed VST3

A button melodica blown by the modulation wheel, with four filters to take the bass away, as Delia Derbyshire did with square waves for *Blue Veils and Golden Sands*. No recordings are used: every sound is calculated.

![The window](manual/images/window.jpg)

**[The manual (PDF)](manual/Blown%20Reed%20Manual.pdf)**

An early version. The plan is `IMPLEMENTATION_PLAN.md`.

- **The wheel is the breath:** louder and brighter together. Key velocity can blow instead.
- **Three reeds:** soprano, alto, and bass an octave down. They were set by ear, not measured from a real melodica.
- **Four filters in a row,** each with its own switch.
- **A drone** of its own notes, or of the keys below a split, with a ring modulator.
- **Tape echo and plate.**
- **Eight cards** keep whole sounds in the song. **Drag as WAV** takes your last phrase to a folder or a track.

Her own account is in the [Radio Scotland interview](https://wikidelia.net/wiki/Radio_Scotland_interview) at WikiDelia.

## Install
Download the zip from [Releases](https://github.com/SJHOne/Blown-Reed/releases/latest), and copy the `Blown Reed.vst3` folder from it to `%LOCALAPPDATA%\Programs\Common\VST3`. It needs 64-bit Windows 10 or later, and is not digitally signed.

## Code
- `dsp/` the reeds, filters and treatments, plain C++17, no JUCE · `plugin/` JUCE 9 plugin and window
- `art/` the Blender script for the window's pictures. Blender is needed only to change them: `blender -b --factory-startup -P art/bench.py -- build/art`, then `python art/pack.py build/art` (needs Pillow)
- `manual/` the manual: `manual/build.py` says how it is made (needs Pillow, pypdf, and Chrome or Edge)
- `trial/` the first sketches of the sound, in Python
- `tests/` engine and plugin tests

## Building
For 64-bit Windows 10 or later: Visual Studio 2022 C++ tools with CMake. The first build downloads JUCE 9.0.7, unless `-DFETCHCONTENT_SOURCE_DIR_JUCE=` names a copy.

    cmake -S . -B build/full -G "Visual Studio 17 2022" -A x64
    cmake --build build/full --config Release --parallel

`release/Make release.bat` builds, tests, packs, and puts a draft release on GitHub.

## Licence
GNU AGPL, version 3: see `LICENSE` and `NOTICE`. An independent tribute, not made or endorsed by the BBC.
