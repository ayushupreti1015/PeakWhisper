/*
  ==============================================================================

    PeakWhisper - Musical peak enhancer
    
    Implementation of the audio processor with transient-focused musical processing.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MicroglitchAudioProcessor::MicroglitchAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#else
     :
#endif
       parameters(*this, nullptr, juce::Identifier("PeakWhisper"),
                  createParameterLayout())
{
    // Get atomic parameter pointers for efficient access in processBlock
    thresholdParam = parameters.getRawParameterValue("threshold");
    effectTypeParam  = parameters.getRawParameterValue("effectType");
    amountParam   = parameters.getRawParameterValue("amount");
    releaseParam  = parameters.getRawParameterValue("release");
}

MicroglitchAudioProcessor::~MicroglitchAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout MicroglitchAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    
    // Threshold parameter (-60 to 0 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "threshold",
        "Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        -24.0f,
        "dB",
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value, 1) + " dB"; }
    ));
    
    // Effect Type parameter
    juce::StringArray effectTypes;
    effectTypes.add("Saturation");
    effectTypes.add("Delay");
    effectTypes.add("Air");
    
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "effectType",
        "Effect Type",
        effectTypes,
        0  // Default: Saturation
    ));
    
    // Amount parameter (0-100% wet)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "amount",
        "Amount",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        50.0f,
        "%",
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value, 1) + "%"; }
    ));
    
    // Release parameter (50-500 ms)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "release",
        "Release",
        juce::NormalisableRange<float>(50.0f, 500.0f, 1.0f),
        200.0f,
        "ms",
        juce::AudioProcessorParameter::genericParameter,
        [](float value, int) { return juce::String(value, 0) + " ms"; }
    ));
    
    return layout;
}

//==============================================================================
const juce::String MicroglitchAudioProcessor::getName() const            { return JucePlugin_Name; }
bool MicroglitchAudioProcessor::acceptsMidi() const                      { return JucePlugin_WantsMidiInput; }
bool MicroglitchAudioProcessor::producesMidi() const                     { return JucePlugin_ProducesMidiOutput; }
bool MicroglitchAudioProcessor::isMidiEffect() const                     { return JucePlugin_IsMidiEffect; }
double MicroglitchAudioProcessor::getTailLengthSeconds() const           { return 0.0; }
int MicroglitchAudioProcessor::getNumPrograms()                          { return 1; }
int MicroglitchAudioProcessor::getCurrentProgram()                       { return 0; }
void MicroglitchAudioProcessor::setCurrentProgram (int)                  {}
const juce::String MicroglitchAudioProcessor::getProgramName (int)       { return {}; }
void MicroglitchAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void MicroglitchAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate   = sampleRate;
    maxEffectSamples    = static_cast<int>(sampleRate * 0.10);    // cap ~100ms
    setLatencySamples(0); // zero latency
    
    const int numChannels = getTotalNumInputChannels();
    
    rmsEnvelope.assign(numChannels, 0.0f);
    effectGate.assign(numChannels, 0.0f);
    fastEnvelope.assign(numChannels, 0.0f);
    slowEnvelope.assign(numChannels, 0.0f);
    triggerEnvelope.assign(numChannels, 0.0f);
    triggerCooldown.assign(numChannels, 0);
    
    airHPState.assign(numChannels, 0.0f);
    airLPState.assign(numChannels, 0.0f);
    tubeHPState.assign(numChannels, 0.0f);
    tubeLPState.assign(numChannels, 0.0f);
    tubeLastSample.assign(numChannels, 0.0f);
    plateAP1State.assign(numChannels, 0.0f);
    plateAP2State.assign(numChannels, 0.0f);
    plateLPState.assign(numChannels, 0.0f);
    plateHPPrev.assign(numChannels, 0.0f);
    delayToneLP.assign(numChannels, 0.0f);
    delayToneHP.assign(numChannels, 0.0f);
    delayFeedback.assign(numChannels, 0.0f);
    wowPhase.assign(numChannels, random.nextFloat() * juce::MathConstants<float>::twoPi);
    flutterPhase.assign(numChannels, random.nextFloat() * juce::MathConstants<float>::twoPi);
    
    // Delay buffer init
    delayMaxSamples = static_cast<int>(sampleRate * 2.0); // up to 2 seconds
    delayBuffer.clear();
    delayBuffer.resize(numChannels);
    delayWritePos.assign(numChannels, 0);
    for (auto& buf : delayBuffer)
        buf.assign(delayMaxSamples, 0.0f);
    
    // Reverb params (short burst)
    reverbParams.roomSize = 0.25f;
    reverbParams.damping = 0.4f;
    reverbParams.width = 0.7f;
    reverbParams.wetLevel = 0.25f;
    reverbParams.dryLevel = 0.0f;
    reverbParams.freezeMode = 0.0f;
    reverb.setParameters(reverbParams);
    
    envelopeHistory.fill(0.0f);
    envelopeHistoryWriteIndex.store(0);
    effectIsActive = false;
}

void MicroglitchAudioProcessor::releaseResources()
{
    delayBuffer.clear();
    delayWritePos.clear();
    airHPState.clear();
    airLPState.clear();
    fastEnvelope.clear();
    slowEnvelope.clear();
    triggerEnvelope.clear();
    triggerCooldown.clear();
    tubeHPState.clear();
    tubeLPState.clear();
    tubeLastSample.clear();
    plateAP1State.clear();
    plateAP2State.clear();
    plateLPState.clear();
    plateHPPrev.clear();
    delayToneLP.clear();
    delayToneHP.clear();
    delayFeedback.clear();
    wowPhase.clear();
    flutterPhase.clear();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool MicroglitchAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void MicroglitchAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    juce::ignoreUnused(midiMessages);
    
    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    // Current parameters
    const float thresholdDb   = thresholdParam->load();
    const int effectTypeInt   = static_cast<int>(effectTypeParam->load());
    const float amountPct     = amountParam->load();
    const float releaseMs     = releaseParam->load();
    const EffectType currentEffectType = static_cast<EffectType>(effectTypeInt);
    
    const float linearThreshold = juce::Decibels::decibelsToGain(thresholdDb);
    const float releaseSamplesVal = (releaseMs / 1000.0f) * static_cast<float>(currentSampleRate);
    const float amount = juce::jlimit(0.0f, 1.0f, amountPct / 100.0f);
    lastDisplayThreshold.store(linearThreshold);
    
    bool anyEffectActive = false;
    float meterMax = 0.0f;
    
    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);
        
        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float inputSample = channelData[sample];
            
            // Update envelope and gate
            const float gate = updateEnvelopeAndGate(inputSample, channel, linearThreshold, releaseSamplesVal);
            meterMax = juce::jmax(meterMax, gate);
            
            // Push envelope for GUI display (lightweight)
            const int histIndex = (envelopeHistoryWriteIndex.load() + 1) % envelopeHistorySize;
            envelopeHistory[histIndex] = rmsEnvelope[channel];
            envelopeHistoryWriteIndex.store(histIndex);
            
            // Parallel effect
            const float wet = processEffect(channel, currentEffectType, amount, inputSample);
            channelData[sample] = inputSample + gate * wet;
            
            if (gate > 0.01f)
                anyEffectActive = true;
        }
    }
    
    effectIsActive = anyEffectActive;
    meterValue = meterMax;
}

//==============================================================================
// DSP Helper Functions
//==============================================================================

float MicroglitchAudioProcessor::updateEnvelopeAndGate(float inputSample, int channel, float linearThreshold, float releaseInSamples)
{
    const float xAbs = std::abs(inputSample);
    
    // Fast transient tracker (~1.5ms attack / 30ms release)
    const float fastAttack = std::exp(-1.0f / (0.0015f * static_cast<float>(currentSampleRate)));
    const float fastRelease = std::exp(-1.0f / (0.030f * static_cast<float>(currentSampleRate)));
    const float fastCoeff = (xAbs > fastEnvelope[channel]) ? fastAttack : fastRelease;
    fastEnvelope[channel] = fastCoeff * fastEnvelope[channel] + (1.0f - fastCoeff) * xAbs;
    
    // Slow body tracker (~15ms attack / 300ms release)
    const float slowAttack = std::exp(-1.0f / (0.015f * static_cast<float>(currentSampleRate)));
    const float slowRelease = std::exp(-1.0f / (0.300f * static_cast<float>(currentSampleRate)));
    const float slowCoeff = (xAbs > slowEnvelope[channel]) ? slowAttack : slowRelease;
    slowEnvelope[channel] = slowCoeff * slowEnvelope[channel] + (1.0f - slowCoeff) * xAbs;
    
    // RMS history for GUI (blend of fast/slow to show musical movement)
    const float env2 = 0.6f * fastEnvelope[channel] * fastEnvelope[channel]
                     + 0.4f * slowEnvelope[channel] * slowEnvelope[channel];
    rmsEnvelope[channel] = std::sqrt(env2 + 1.0e-12f);
    
    // Crest factor based dynamic thresholding for more organic hits
    const float crest = slowEnvelope[channel] > 1.0e-5f ? fastEnvelope[channel] / (slowEnvelope[channel] + 1.0e-5f) : 1.0f;
    const float crestBoost = juce::jlimit(0.0f, 0.7f, (crest - 1.0f) * 0.4f);
    const float dynamicThreshold = linearThreshold * juce::jmax(0.35f, 1.0f - crestBoost * 0.55f);
    const float gateTarget = (fastEnvelope[channel] > dynamicThreshold) ? 1.0f : 0.0f;
    
    // Slight attack smoothing plus user-defined release
    const float attackSamples = juce::jmax(1.0f, 0.003f * static_cast<float>(currentSampleRate));
    const float attackCoeff = std::exp(-1.0f / attackSamples);
    const float releaseCoeff = releaseInSamples > 1.0f ? std::exp(-1.0f / releaseInSamples) : 0.0f;
    const float gateCoeff = (gateTarget > effectGate[channel]) ? attackCoeff : releaseCoeff;
    effectGate[channel] = effectGate[channel] + (gateTarget - effectGate[channel]) * (1.0f - gateCoeff);
    
    // Per-hit macro envelope (for the "do something crazy" bursts)
    if (gateTarget > 0.5f && effectGate[channel] < 0.2f && triggerCooldown[channel] <= 0)
    {
        triggerEnvelope[channel] = 1.0f;
        triggerCooldown[channel] = static_cast<int>(currentSampleRate * 0.04); // ~40ms minimum gap
    }
    if (triggerCooldown[channel] > 0)
        --triggerCooldown[channel];
    triggerEnvelope[channel] *= 0.9955f; // decays musically
    
    const float musicalGate = juce::jlimit(0.0f, 1.0f, effectGate[channel] + crestBoost * 0.25f);
    return musicalGate;
}

float MicroglitchAudioProcessor::processEffect(int channel, EffectType effectType, float amount, float inputSample)
{
    // Boost effect intensity on transient hits
    const float finalAmount = juce::jlimit(0.0f, 1.0f, amount + triggerEnvelope[channel] * 0.3f);
    
    switch (effectType)
    {
        case EffectType::TubeSat:
        {
            // Warm vintage tube saturation
            const float drive = juce::jmap(finalAmount, 0.0f, 1.0f, 1.2f, 4.5f);
            
            // Tube-style asymmetric saturation (more even harmonics)
            const float bias = 0.08f * finalAmount;  // DC bias for asymmetry
            float x = inputSample + bias;
            
            // Multi-stage soft clipping (like cascaded tube stages)
            // Stage 1: gentle compression
            x = x * drive;
            x = x / (1.0f + std::abs(x) * 0.3f);
            
            // Stage 2: soft clipping with even harmonics
            x = x - 0.25f * x * x * x;
            float saturated = std::tanh(x * 1.5f);
            
            // Remove DC bias
            saturated = saturated - std::tanh(bias * drive * 1.5f);
            
            // Tube warmth: strong low-pass for that warm, dark sound
            const float lpCoeff = std::exp(-2.0f * juce::MathConstants<float>::pi * 5000.0f / static_cast<float>(currentSampleRate));
            tubeLPState[channel] = lpCoeff * tubeLPState[channel] + (1.0f - lpCoeff) * saturated;
            
            // Add subtle second harmonic for tube character
            const float harmonic = 0.15f * finalAmount * std::sin(inputSample * juce::MathConstants<float>::pi);
            
            return (tubeLPState[channel] + harmonic - inputSample) * juce::jmap(finalAmount, 0.0f, 1.0f, 0.6f, 1.0f);
        }
        
        case EffectType::DelayTap:
        {
            // Simple delay with feedback
            double bpm = 120.0;
            if (auto* ph = getPlayHead())
            {
                juce::AudioPlayHead::CurrentPositionInfo info;
                if (ph->getCurrentPosition(info) && info.bpm > 10.0)
                    bpm = info.bpm;
            }
            
            // Quarter note delay time
            const float targetTapSamples = static_cast<float>((60.0 / bpm) * currentSampleRate * 0.5f);
            delayTapSamples = delayTapSamples + 0.1f * (targetTapSamples - delayTapSamples);
            const int tap = juce::jlimit(1, delayMaxSamples - 1, static_cast<int>(delayTapSamples));
            
            // Read delayed signal
            const int readPos = (delayWritePos[channel] - tap + delayMaxSamples) % delayMaxSamples;
            float delayed = delayBuffer[channel][readPos];
            
            // Darken repeats (analog character)
            const float lpCoeff = std::exp(-2.0f * juce::MathConstants<float>::pi * 5000.0f / static_cast<float>(currentSampleRate));
            delayToneLP[channel] = lpCoeff * delayToneLP[channel] + (1.0f - lpCoeff) * delayed;
            
            // Feedback control
            const float feedbackAmount = juce::jmap(finalAmount, 0.0f, 1.0f, 0.4f, 0.75f);
            delayFeedback[channel] = delayToneLP[channel] * feedbackAmount;
            
            // Write to delay line
            delayBuffer[channel][delayWritePos[channel]] = std::tanh(inputSample + delayFeedback[channel]);
            delayWritePos[channel] = (delayWritePos[channel] + 1) % delayMaxSamples;
            
            const float mix = juce::jmap(finalAmount, 0.0f, 1.0f, 0.5f, 1.0f);
            return delayToneLP[channel] * mix;
        }
        
        case EffectType::AirLift:
        {
            // High-frequency boost for air and presence
            const float hpCoeff = std::exp(-2.0f * juce::MathConstants<float>::pi * 2500.0f / static_cast<float>(currentSampleRate));
            airHPState[channel] = inputSample + hpCoeff * (airHPState[channel] - inputSample);
            float highs = inputSample - airHPState[channel];
            
            // Boost highs with saturation for harmonics
            const float boost = juce::jmap(finalAmount, 0.0f, 1.0f, 2.5f, 6.5f);
            highs = highs * boost;
            float excited = std::tanh(highs * 2.5f) * 0.4f;
            
            const float mix = juce::jmap(finalAmount, 0.0f, 1.0f, 0.6f, 1.0f);
            return (highs + excited) * mix;
        }
    }
    
    return 0.0f;
}

void MicroglitchAudioProcessor::getEnvelopeHistory(std::vector<float>& dest) const
{
    dest.resize(envelopeHistorySize);
    const int start = envelopeHistoryWriteIndex.load();
    for (int i = 0; i < envelopeHistorySize; ++i)
    {
        const int idx = (start + i) % envelopeHistorySize;
        dest[i] = envelopeHistory[idx];
    }
}

//==============================================================================
bool MicroglitchAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* MicroglitchAudioProcessor::createEditor() { return new MicroglitchAudioProcessorEditor (*this); }

//==============================================================================
void MicroglitchAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MicroglitchAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    
    if (xmlState.get() != nullptr && xmlState->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MicroglitchAudioProcessor();
}
