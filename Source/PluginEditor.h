/*
  ==============================================================================

    PeakWhisper - Plugin Editor GUI
    
    A clean, minimal interface with professional aesthetics suitable for
    a university portfolio.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
    Custom rotary slider look and feel for a professional appearance
*/
class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel();
    
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                         juce::Slider& slider) override;
};

//==============================================================================
/**
    PeakWhisper Audio Processor Editor
    
    Features:
    - Threshold slider (controls RMS trigger in dB)
    - Effect Type combo box (Tube Sat / Reverb Burst / Delay Tap / Air Lift)
    - Amount slider (wet mix)
    - Release slider (recovery time)
    - LED indicator (lights up when effect active)
*/
class MicroglitchAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    MicroglitchAudioProcessorEditor (MicroglitchAudioProcessor&);
    ~MicroglitchAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    // Timer callback for LED indicator animation
    void timerCallback() override;

private:
    // Reference to the processor
    MicroglitchAudioProcessor& audioProcessor;
    
    // Custom look and feel
    CustomLookAndFeel customLookAndFeel;
    
    // UI Components
    juce::Slider thresholdSlider;
    juce::Label thresholdLabel;
    
    juce::ComboBox effectTypeCombo;
    juce::Label effectTypeLabel;
    
    juce::Slider amountSlider;
    juce::Label amountLabel;
    
    juce::Slider releaseSlider;
    juce::Label releaseLabel;
    
    // LED indicator for peak activity
    bool ledState = false;
    
    // Envelope graph data
    std::vector<float> envelopeHistory;
    float displayThreshold = 0.5f;
    float meterValue = 0.0f;
    
    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> effectTypeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amountAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicroglitchAudioProcessorEditor)
};
