# PeakWhisper - Build Guide

## Prerequisites Check

Before building, ensure you have:

1. **JUCE Framework** installed
   - Download from: https://juce.com/get-juce/
   - Version 6.0 or later recommended
   - Set JUCE path in Projucer global settings

2. **Xcode** (for macOS)
   - Version 12.0 or later
   - Command Line Tools installed
   - Open Xcode at least once to accept license

3. **Projucer** application
   - Should be in the JUCE download
   - Located at: `JUCE/Projucer.app`

## Step-by-Step Build Instructions

### Step 1: Configure JUCE Modules Path

1. Open Projucer application
2. Go to **Projucer → Settings** (or **File → Global Settings**)
3. Under "Modules", set path to your JUCE installation
   - Example: `/Users/yourusername/JUCE/modules`
4. Click OK to save

### Step 2: Open and Resave Project

1. Open the Projucer file:
   ```bash
   cd /Users/auabstract/Documents/microglitch/microglitch
   open microglitch.jucer
   ```

2. In Projucer, the project should load with all source files visible

3. **Important**: Click **"Save Project"** or **File → Save Project**
   - This regenerates the Xcode project with correct paths
   - Ensures all modules are properly linked

### Step 3: Build in Xcode

1. Open the generated Xcode project:
   ```bash
   open Builds/MacOSX/microglitch.xcodeproj
   ```

2. Select build configuration:
   - **Debug** for testing (includes debugging symbols)
   - **Release** for final version (optimized)

3. Select target:
   - Choose **microglitch - VST3** from the scheme dropdown

4. Build the project:
   - Press **⌘B** or select **Product → Build**

5. Wait for compilation (should take 1-3 minutes first time)

### Step 4: Locate Your Plugin

After successful build, find your plugin at:

**Debug build**:
```
~/Library/Audio/Plug-Ins/VST3/microglitch.vst3
```

**Release build**:
```
~/Library/Audio/Plug-Ins/VST3/microglitch.vst3
```

## Testing Your Plugin

### Step 1: Rescan Plugins in Your DAW

Different DAWs have different methods:

**Logic Pro**:
- Quit and restart Logic Pro
- It auto-scans on startup

**Ableton Live**:
- Preferences → Plug-Ins
- Click "Rescan"

**Reaper**:
- Preferences → Plug-ins → VST
- Click "Re-scan"

### Step 2: Load the Plugin

1. Create an audio track
2. Add an effect
3. Look for "PeakWhisper" or "microglitch" in your plugin list
4. Load it on the track

### Step 3: Test Functionality

1. Play some audio through it (drums work best)
2. Adjust **Sensitivity** slider
3. Try different **Glitch Types**
4. Watch the **LED indicator** light up on peaks
5. Adjust **Intensity** to change effect strength

## Troubleshooting Common Issues

### Issue: "JUCE modules not found"

**Solution**:
1. Open Projucer
2. File → Global Settings
3. Set correct JUCE modules path
4. Save and close Projucer
5. Reopen your project and save again

### Issue: Build fails with "JuceHeader.h not found"

**Solution**:
1. In Projucer, check that all modules are enabled (green checkmarks)
2. Click "Save Project" to regenerate
3. Close and reopen Xcode project
4. Clean build folder: Product → Clean Build Folder (⌘⇧K)
5. Build again

### Issue: Plugin doesn't appear in DAW

**Check**:
1. VST3 file exists at `~/Library/Audio/Plug-Ins/VST3/microglitch.vst3`
2. File is not corrupted (should be a bundle/package)
3. DAW has been restarted or rescanned
4. DAW supports VST3 plugins
5. No crash on load (check Console.app for errors)

### Issue: Xcode asks for code signing

**Solution**:
1. In Xcode, select the project in navigator
2. Under "Signing & Capabilities"
3. Set "Team" to your Apple ID or "None"
4. Uncheck "Automatically manage signing" if needed
5. For local testing, signing is not required

### Issue: macOS blocks the plugin (Gatekeeper)

**Solution**:
1. Open System Settings
2. Privacy & Security
3. Look for message about blocked plugin
4. Click "Allow Anyway"
5. Restart DAW

### Issue: Plugin crashes on load

**Debug steps**:
1. Open Console.app
2. Filter for "microglitch" or your DAW name
3. Load plugin in DAW
4. Check Console for crash logs
5. Common causes:
   - Missing JUCE modules
   - Incorrect parameter initialization
   - Memory access issues

## Building for Distribution

If you want to share your plugin:

### Step 1: Build Release Version

1. Select "Release" scheme in Xcode
2. Build (⌘B)
3. Release build has optimizations enabled

### Step 2: Code Sign (Optional but Recommended)

1. Get Apple Developer account
2. Create Developer ID certificate
3. In Xcode: Select project → Signing & Capabilities
4. Set your Team and Certificate
5. Build

### Step 3: Package

1. Locate the .vst3 bundle
2. Compress to .zip:
   ```bash
   cd ~/Library/Audio/Plug-Ins/VST3/
   zip -r microglitch.zip microglitch.vst3
   ```

3. Test on another Mac to ensure it works

## Performance Verification

### Check CPU Usage

1. Load plugin in DAW
2. Play audio through it
3. Open Activity Monitor
4. Check your DAW's CPU usage
5. Should be <5% CPU for single instance

### Check for Audio Dropouts

1. Set buffer size to 256 samples in DAW
2. Load multiple instances (5-10)
3. Play audio
4. Listen for clicks, pops, or dropouts
5. If dropouts occur, optimize processBlock()

## Development Tips

### Debugging in Xcode

1. Build Debug configuration
2. Product → Scheme → Edit Scheme
3. Under "Run", set Executable to your DAW
4. Set breakpoints in your code
5. Click Run (⌘R)
6. Xcode launches DAW, you can debug live

### Quick Rebuild Workflow

1. Make code changes
2. Save files
3. In Xcode: ⌘B to build
4. Quit and restart DAW
5. Test changes

### Logging for Debug

Add temporary logging:
```cpp
DBG("Peak detected! Channel: " + String(channel));
```

View logs in Xcode console or Console.app

## Common Build Warnings (Safe to Ignore)

- "Unused variable 'midiMessages'" - Normal, we don't use MIDI
- "Implicit conversion loses integer precision" - If values are small enough
- Deprecation warnings from JUCE - Will be fixed in JUCE updates

## Next Steps After Successful Build

1. ✅ Test with various audio sources
2. ✅ Record demo videos for portfolio
3. ✅ Test parameter automation in DAW
4. ✅ Get feedback from peers/instructors
5. ✅ Consider additional features for future versions

---

**Need Help?**

- JUCE Forum: https://forum.juce.com/
- JUCE Documentation: https://docs.juce.com/
- Check your specific DAW's plugin troubleshooting guide

**Good luck with your build! 🎵**
