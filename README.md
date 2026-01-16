# PeakWhisper

A transient-driven audio enhancement VST3 plugin that adds character only to the peaks in your audio.

![Plugin Interface](https://via.placeholder.com/800x400.png?text=PeakWhisper+Plugin+Interface)

## Overview

PeakWhisper detects transients (drum hits, guitar plucks, vocal pops) and applies effects specifically to those moments while leaving everything else untouched. Inspired by artists like mk.gee who use transients as musical triggers to create dynamic, responsive soundscapes.

## Features

- **Intelligent Transient Detection** - Dual envelope followers with crest factor analysis
- **Three Effects**:
  - **Saturation** - Warm tube harmonics with multi-stage soft clipping
  - **Delay** - Tempo-synced eighth-note echoes with adaptive feedback
  - **Air** - High-frequency lift with harmonic excitation
- **Zero Latency** - Real-time sample-by-sample processing
- **Visual Feedback** - LED indicator and envelope display
- **Macro Bursts** - Dynamic intensity variation on strong hits

## Technical Details

- **Framework**: JUCE 6+
- **Format**: VST3
- **Language**: C++
- **Platform**: macOS (Intel/Apple Silicon)
- **DSP**: Custom envelope followers, dynamic thresholding, parallel processing

## Building

### Prerequisites
- macOS 10.13+
- Xcode 12+
- JUCE Framework

### Build Instructions

1. Open `microglitch.jucer` in Projucer
2. Click "Save Project" to generate Xcode project
3. Open `Builds/MacOSX/microglitch.xcodeproj`
4. Build (⌘B)
5. Plugin outputs to `~/Library/Audio/Plug-Ins/VST3/microglitch.vst3`

## Usage

1. Load plugin on any audio track
2. Adjust **Threshold** to select which peaks trigger effects
3. Choose **Effect Type** (Saturation, Delay, or Air)
4. Set **Amount** to control effect intensity
5. Adjust **Release** for gate behavior

## Parameters

| Parameter | Range | Description |
|-----------|-------|-------------|
| Threshold | -60 to 0 dB | Controls which peaks are detected |
| Effect Type | 3 choices | Saturation, Delay, or Air |
| Amount | 0-100% | Effect intensity/wet mix |
| Release | 50-500 ms | Gate release time |

## Inspiration

Built to explore how transients can be musical triggers rather than just control signals. The goal was creating a plugin that feels alive and responsive to the music's natural dynamics.

## Author

Created as part of a portfolio project demonstrating real-time audio DSP and plugin development skills.

## License

Educational/Portfolio Project

---

**Technologies**: C++ • JUCE • DSP • VST3 • Xcode
