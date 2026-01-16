# PeakWhisper DSP Algorithm Reference

## Signal Flow Diagram

```
Input Audio
    ↓
[Write to Circular Buffer] ← Always happening
    ↓
[Envelope Follower] ← Track amplitude
    ↓
[Compare to Threshold] ← Based on Sensitivity
    ↓
   Peak?
    ├─ No → [Pass Through] → Output
    │       [Decrement Cooldown]
    │
    └─ Yes → [Trigger Glitch] → [Apply Effect] → Output
             [Start Cooldown]
             [Set Read Position]
```

## Core Algorithms

### 1. Envelope Follower

**Purpose**: Track the dynamic amplitude of the signal

**Math**:
```
inputAbs = |sample|

if inputAbs > envelope:
    // Attack phase (fast response to increases)
    envelope = 0.99 × envelope + 0.01 × inputAbs
else:
    // Release phase (slow decay)
    envelope = 0.9995 × envelope
```

**Coefficients Explained**:
- Attack (0.99): 99% previous value + 1% new value
  - Time constant ≈ 1ms at 44.1kHz
  - Responds quickly to transients
  
- Release (0.9995): 99.95% previous value
  - Time constant ≈ 100ms at 44.1kHz
  - Slowly decays, maintains "loudness" perception

**Why these values?**:
- Attack must be fast enough to catch transients (drum hits, plucks)
- Release must be slow enough to not retrigger on same sound
- Balance between responsiveness and stability

### 2. Threshold Detection

**Purpose**: Decide which peaks are "loud enough" to process

**Math**:
```
// User parameter: sensitivity (0-100)
// Convert to threshold (inverted relationship)
threshold = map(sensitivity, 0→100, 0.95→0.05)

isPeak = (envelope > threshold) AND (cooldown == 0)
```

**Mapping Explained**:
- Sensitivity 0% → threshold 0.95 → only peaks > 95% max trigger
- Sensitivity 50% → threshold 0.50 → peaks > 50% max trigger
- Sensitivity 100% → threshold 0.05 → almost everything triggers

**Cooldown Mechanism**:
```
When peak detected:
    cooldownCounter = sampleRate × 0.05  // 50ms

Every sample:
    if cooldownCounter > 0:
        cooldownCounter--
        // Cannot detect new peaks during cooldown
```

### 3. Circular Buffer Operations

**Purpose**: Store recent audio history for glitch effects

**Structure**:
```
Buffer size: 4800 samples (~100ms at 48kHz)
Write position: Always advancing
Read position: Set when peak detected
```

**Write Operation** (every sample):
```
buffer[writePos] = inputSample
writePos = (writePos + 1) % bufferSize  // Wrap around
```

**Read Operation** (during glitch):
```
// Varies by effect type
index = (startPos - offset + bufferSize) % bufferSize
outputSample = buffer[index]
```

**Why modulo (%)?**:
- Handles wraparound automatically
- No need for if-statements
- Efficient and clean

### 4. Glitch Effects

#### Stutter Algorithm

**Concept**: Loop a small slice of audio

**Implementation**:
```
loopLength = map(intensity, 0→100, 200→50 samples)
readOffset = (glitchCounter / 2) % loopLength
index = (readPos - readOffset) % bufferSize
output = buffer[index]
```

**How it sounds**:
- Creates rhythmic repetition
- Shorter loop = faster stutter
- Like a DJ scratching or broken record

**Visual representation**:
```
Original:   [----*----]
Stutter:    [--*-*-*-]  (repeating the peak region)
```

#### Reverse Algorithm

**Concept**: Play the audio backwards from the peak

**Implementation**:
```
readOffset = glitchCounter
index = (readPos - readOffset) % bufferSize
output = buffer[index]
```

**How it sounds**:
- Reverses the audio leading up to the peak
- Creates "sucking back" effect
- Psychoacoustic "rewind" sensation

**Visual representation**:
```
Original:   [abcd*efgh]
Reverse:    [dcba*efgh]  (reversed leading up to *)
```

#### Pitch Blip Algorithm

**Concept**: Change playback speed for pitch shifting

**Implementation**:
```
pitchFactor = map(intensity, 0→100, 0.8→2.0)
readOffset = int(glitchCounter × pitchFactor)
index = (readPos - readOffset) % bufferSize
output = buffer[index]

// Add character with modulation
modulation = 1.0 + 0.2 × sin(glitchCounter × 0.1)
output *= modulation
```

**How it sounds**:
- Faster playback (>1.0) = higher pitch
- Slower playback (<1.0) = lower pitch
- Modulation adds "warble" character

**Visual representation**:
```
Original:   [----*----]  (plays 1 sample per cycle)
Fast:       [--*--]      (plays 2 samples per cycle → higher pitch)
Slow:       [------*------]  (plays 0.5 samples per cycle → lower pitch)
```

## Parameter Mapping Reference

### Sensitivity → Threshold

| Sensitivity | Threshold | Behavior |
|-------------|-----------|----------|
| 0%          | 0.95      | Very few peaks (only loudest) |
| 25%         | 0.725     | Occasional peaks |
| 50%         | 0.50      | Moderate triggering |
| 75%         | 0.275     | Frequent triggering |
| 100%        | 0.05      | Almost constant (very sensitive) |

### Intensity → Effect Parameters

#### For Stutter:
| Intensity | Loop Length | Effect |
|-----------|-------------|---------|
| 0%        | 200 samples | Long, slow stutter |
| 50%       | 125 samples | Medium stutter rate |
| 100%      | 50 samples  | Fast, frantic stutter |

#### For Reverse:
| Intensity | Length | Effect |
|-----------|--------|---------|
| 0%        | 5ms    | Very short reverse |
| 50%       | 27ms   | Noticeable reverse |
| 100%      | 50ms   | Long reverse tail |

#### For Pitch Blip:
| Intensity | Pitch Factor | Effect |
|-----------|--------------|---------|
| 0%        | 0.8x         | Slightly lower pitch |
| 50%       | 1.4x         | Moderate pitch up |
| 100%      | 2.0x         | Octave up |

## Computational Complexity

### Per Sample Operations

**Peak Detection**:
- 1 absolute value: `O(1)`
- 2 comparisons: `O(1)`
- 1 multiplication, 1 addition: `O(1)`
- **Total: O(1)** - constant time

**Buffer Write**:
- 1 array access: `O(1)`
- 1 modulo operation: `O(1)`
- **Total: O(1)**

**Glitch Effect** (when active):
- 1-2 multiplications: `O(1)`
- 1 modulo operation: `O(1)`
- 1 array access: `O(1)`
- 1 sine function (pitch blip): `O(1)`
- **Total: O(1)**

**Overall Complexity**: O(1) per sample - extremely efficient!

## Memory Usage

**Per Channel**:
- Circular buffer: `4800 × 4 bytes = 19.2 KB`
- State variables: `~40 bytes`
- **Total per channel: ~19.3 KB**

**For Stereo**:
- Total: `~38.6 KB`
- Negligible compared to typical plugin memory footprint

## Latency Analysis

**Inherent Latency**: 0 samples

**Why**:
- No lookahead buffer required
- Processes sample-by-sample as it arrives
- Peak detection uses only current and past samples
- Glitch effects read from history buffer

**Comparison**:
- FFT-based effects: 512-2048 samples latency
- Compressors with lookahead: 100-1000 samples
- PeakWhisper: 0 samples ✓

## Stability Considerations

### Preventing Instability

1. **Soft Clipping**:
   ```cpp
   output = tanh(output);  // Smoothly limits to ±1.0
   ```

2. **Envelope Bounds**:
   - Envelope naturally stays in [0, maxInput]
   - Attack/release coefficients < 1.0
   - No risk of divergence

3. **Buffer Overflow Prevention**:
   - Modulo arithmetic handles all wraparound
   - Fixed buffer size prevents growth
   - No dynamic allocation

4. **Denormal Prevention**:
   ```cpp
   juce::ScopedNoDenormals noDenormals;
   ```
   - Prevents CPU slowdown from tiny floating point values

### Edge Cases Handled

- **Silence**: Envelope decays to zero, no false triggers
- **DC Offset**: Absolute value handles positive/negative offsets
- **Extreme Levels**: Tanh() prevents clipping
- **Rapid Peaks**: Cooldown prevents overlap
- **Channel Mismatch**: Each channel processed independently

## Testing Methodology

### Unit Test Ideas

1. **Envelope Follower**:
   - Input: impulse → expect fast attack
   - Input: silence → expect slow decay
   - Input: constant level → expect convergence

2. **Peak Detection**:
   - Various thresholds → count detected peaks
   - With/without cooldown → verify triggering

3. **Circular Buffer**:
   - Write/read cycles → verify no data corruption
   - Wraparound → verify continuity

4. **Glitch Effects**:
   - Each type → verify output characteristics
   - Extreme parameters → verify stability

### Integration Testing

1. Load in DAW
2. Process various audio types
3. Automate parameters
4. Stress test with extreme settings
5. Monitor CPU and memory usage

---

**This algorithm is simple, efficient, and effective - perfect for explaining in an interview!**
