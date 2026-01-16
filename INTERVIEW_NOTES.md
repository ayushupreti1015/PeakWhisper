# PeakWhisper - Interview Discussion Points

## Project Overview

A VST3 audio effect plugin that applies creative glitch effects only to the loudest transient peaks in an audio signal, leaving the rest of the audio untouched.

## Key Technical Concepts to Explain

### 1. Peak Detection Algorithm

**What it does**: Identifies short transients/micro-peaks in the audio signal

**How it works**:
```
1. Envelope Follower (lines 245-258 in PluginProcessor.cpp)
   - Takes absolute value of each input sample
   - Uses different coefficients for attack vs. release
   - Attack (0.99): Responds quickly to increases in amplitude
   - Release (0.9995): Decays slowly when amplitude decreases
   - This creates a smooth envelope that follows the audio dynamics

2. Threshold Comparison
   - User's Sensitivity parameter (0-100%) maps to threshold (0.95-0.05)
   - Inverted mapping: higher sensitivity = lower threshold = more peaks detected
   - Peak detected when envelope exceeds threshold

3. Cooldown Period (50ms)
   - Prevents overlapping glitches
   - Ensures glitches don't trigger too frequently
   - Calculated in prepareToPlay() based on sample rate
```

**Why this approach**:
- Simple and efficient (no complex FFT or filter banks)
- Works in real-time with minimal latency
- Easily tunable by user via Sensitivity parameter

### 2. Circular Buffer System

**Purpose**: Store recent audio history for glitch effects

**Implementation** (see PluginProcessor.h lines 71-74):
```cpp
std::vector<std::vector<float>> glitchBuffer;  // Per-channel
static constexpr int maxGlitchSamples = 4800;  // ~100ms at 48kHz
```

**How it works**:
- Constantly writes incoming audio to circular buffer
- When peak detected, captures current buffer position
- Glitch effects read from buffer in different ways:
  - Stutter: Loops over small section
  - Reverse: Reads backwards
  - Pitch Blip: Reads at different speed

**Benefits**:
- No dynamic memory allocation during audio processing
- Fixed-size buffer prevents memory growth
- Modulo arithmetic (`% maxGlitchSamples`) handles wraparound

### 3. Three Glitch Effects

#### Stutter Effect (lines 266-276)
```
- Repeats a small slice of audio
- Loop length controlled by Intensity parameter
- Read position advances slowly, creating stutter rhythm
- Like a broken CD or vinyl skip
```

#### Reverse Effect (lines 278-286)
```
- Plays audio snippet backwards
- Reads buffer in reverse from peak point
- Creates "sucking back" or rewind effect
- Simple but effective for transients
```

#### Pitch Blip Effect (lines 288-305)
```
- Naive pitch shifting via playback speed change
- Faster playback = higher pitch (up to 2x)
- Slower playback = lower pitch (down to 0.8x)
- Adds subtle amplitude modulation with sine wave
- Not perfect pitch shifting, but adds character
```

### 4. Thread Safety

**Challenge**: GUI runs on main thread, audio on real-time thread

**Solutions implemented**:
```cpp
// Atomic parameters for lock-free access (PluginProcessor.h line 65-67)
std::atomic<float>* sensitivityParam = nullptr;
std::atomic<float>* glitchTypeParam = nullptr;
std::atomic<float>* intensityParam = nullptr;

// Atomic LED state (line 81)
std::atomic<bool> peakIsActive{false};
```

**Why atomic variables**:
- No mutex locks needed (locks can cause audio dropouts)
- Safe concurrent read/write between threads
- Minimal performance overhead

### 5. Parameter Management

**AudioProcessorValueTreeState** (APVTS):
- JUCE's system for managing plugin parameters
- Handles DAW automation, preset save/load
- Automatically converts between normalized (0-1) and display values

**Parameter definitions** (PluginProcessor.cpp lines 43-88):
```cpp
createParameterLayout() {
    // Sensitivity: 0-100%, controls threshold
    // GlitchType: Choice (Stutter/Reverse/Pitch)
    // Intensity: 0-100%, controls effect strength
}
```

**Parameter Attachments** in GUI:
- Links UI controls directly to parameters
- Bidirectional: changes in DAW affect UI and vice versa

### 6. GUI Design Philosophy

**Goals**:
- Professional appearance for portfolio
- Human-designed look (not AI-generated)
- Clear visual feedback

**Implementation details**:
```
Custom LookAndFeel class (PluginEditor.cpp lines 18-54):
- Custom rotary slider drawing with arc indicator
- Consistent color scheme (dark blues, subtle grays)
- Smooth animations and gradients

LED Indicator:
- Visual feedback of peak processing
- Updates at 30 Hz (Timer callback)
- Glows green when peaks detected
```

### 7. Performance Optimization

**Zero-latency processing**:
- Non-peak audio passes through unchanged
- No lookahead buffer needed
- Minimal algorithmic delay

**Efficient operations**:
- Simple math (no expensive operations in audio loop)
- Pre-calculated values (cooldown samples, etc.)
- Per-channel processing allows compiler optimization

**Memory management**:
- All buffers allocated in prepareToPlay()
- No allocations in processBlock()
- Fixed-size vectors for predictable performance

## Common Interview Questions

### "Why JUCE?"
- Industry-standard framework for audio plugins
- Cross-platform capability
- Excellent documentation and community
- Handles complex DAW interaction details

### "Why these three effects?"
- Simple to implement and explain
- Distinct sonic characteristics
- Demonstrate different buffer manipulation techniques
- Easy to hear and demonstrate

### "What would you improve?"
- Add dry/wet mix control
- Implement more sophisticated pitch shifting (phase vocoder)
- Add MIDI trigger option
- Adjustable cooldown period
- Stereo linking/unlinking option
- Preset system

### "How did you test it?"
- Tested with various audio sources (drums, vocals, synths)
- Checked in multiple DAWs (Logic, Ableton, Reaper)
- Verified parameter automation works correctly
- Stress tested with edge cases (silence, extremely loud audio)
- Checked CPU usage with Activity Monitor

## Code Highlights to Show

1. **cleanest DSP code**: detectPeak() function (lines 245-258)
2. **Most complex logic**: applyGlitchEffect() switch statement (lines 262-305)
3. **Best practices**: Parameter setup with APVTS (lines 43-88)
4. **UI polish**: Custom rotary slider drawing (lines 27-54)

## Talking Points

- "I chose a simple peak detection method because it's efficient and effective"
- "The circular buffer technique is standard in real-time audio processing"
- "I used atomic variables to avoid mutex locks in the audio thread"
- "The GUI uses custom drawing for a professional, portfolio-ready appearance"
- "The code is heavily commented to demonstrate understanding"

## Demo Suggestions

1. Load on a drum loop - show how it catches snare/kick hits
2. Adjust Sensitivity to show selectivity
3. Switch between glitch types to show different characters
4. Show LED indicator responding to peaks
5. Demonstrate in DAW with automation

---

**Remember**: You built this from scratch. You understand every line. Be confident!
