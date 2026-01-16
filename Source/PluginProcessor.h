/*
  ==============================================================================

    PeakWhisper - A creative plugin for transient peaks
    
    Detects transients and applies effects (saturation, reverb, delay, air)
    only to the peaks, leaving everything else untouched.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    PeakWhisper Audio Processor
    
    This plugin detects short transients/micro-peaks in the input audio and applies
    a chosen effect only to the top X% of peaks. The Sensitivity parameter controls
    which peaks are selected, while Intensity controls the strength of the effect.
*/
class MicroglitchAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    MicroglitchAudioProcessor();
    ~MicroglitchAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    
    //==============================================================================
    // Parameter management
    juce::AudioProcessorValueTreeState& getValueTreeState() { return parameters; }
    
    // Get effect activity status (for LED indicator in GUI)
    bool isEffectActive() const { return effectIsActive.load(); }
    
    // Fetch a copy of the envelope history for GUI display
    void getEnvelopeHistory(std::vector<float>& dest) const;
    
    // Current threshold used for display
    float getDisplayThreshold() const { return lastDisplayThreshold.load(); }
    
    // Meter value for GUI
    float getMeterValue() const { return meterValue.load(); }

private:
    //==============================================================================
    // Musical enhancement types
    enum class EffectType
    {
        TubeSat = 0,
        DelayTap,
        AirLift
    };
    
    // Parameter value tree state for managing plugin parameters
    juce::AudioProcessorValueTreeState parameters;
    
    // Atomic parameters (thread-safe access from GUI)
    std::atomic<float>* thresholdParam = nullptr;   // dB
    std::atomic<float>* effectTypeParam = nullptr;
    std::atomic<float>* amountParam = nullptr;      // wet mix
    std::atomic<float>* releaseParam = nullptr;     // ms
    
    // Detection state (per channel)
    std::vector<float> rmsEnvelope;    // RMS envelope
    std::vector<float> effectGate;     // gate 0..1
    std::vector<float> fastEnvelope;   // fast detector for transients
    std::vector<float> slowEnvelope;   // slow detector for crest factor
    std::vector<float> triggerEnvelope; // decays after a hit for macro bursts
    std::vector<int> triggerCooldown;   // samples left before next macro
    
    // Effect states
    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;
    
    std::vector<std::vector<float>> delayBuffer;
    std::vector<int> delayWritePos;
    int delayMaxSamples = 0;
    float delayTapSamples = 0.0f;
    
    std::vector<float> airHPState;
    std::vector<float> airLPState;
    std::vector<float> tubeHPState;
    std::vector<float> tubeLPState;
    std::vector<float> tubeLastSample;
    std::vector<float> plateAP1State;
    std::vector<float> plateAP2State;
    std::vector<float> plateLPState;
    std::vector<float> plateHPPrev;
    std::vector<float> delayToneLP;
    std::vector<float> delayToneHP;
    std::vector<float> delayFeedback;
    std::vector<float> wowPhase;
    std::vector<float> flutterPhase;
    
    // Processing parameters
    double currentSampleRate = 44100.0;
    int maxEffectSamples = 4410;       // cap window ~100ms
    
    // Activity indicator and meter
    std::atomic<bool> effectIsActive{false};
    std::atomic<float> meterValue{0.0f};
    
    // Envelope history for GUI graph
    static constexpr int envelopeHistorySize = 256;
    std::array<float, envelopeHistorySize> envelopeHistory{};
    std::atomic<int> envelopeHistoryWriteIndex{0};
    std::atomic<float> lastDisplayThreshold{0.5f};
    
    // Random generator for subtle parameter drift
    juce::Random random;
    
    //==============================================================================
    // DSP Helper functions
    
    /**
        Updates RMS envelope and gate
        @param inputSample The input audio sample
        @param channel The audio channel being processed
        @param linearThreshold Linear threshold level
        @param releaseInSamples Release time in samples
        @return Gate value 0..1
    */
    float updateEnvelopeAndGate(float inputSample, int channel, float linearThreshold, float releaseInSamples);
    
    /**
        Applies the selected enhancement in parallel and returns the wet sample
    */
    float processEffect(int channel, EffectType effectType, float amount, float inputSample);
    
    /**
        Creates the parameter layout for AudioProcessorValueTreeState
    */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    //
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicroglitchAudioProcessor)
};
