/*
  ==============================================================================

    PeakWhisper - Plugin Editor Implementation
    
    Clean, professional GUI design with custom styling.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Custom Look and Feel Implementation
//==============================================================================

CustomLookAndFeel::CustomLookAndFeel()
{
    // Set professional color scheme
    setColour(juce::Slider::thumbColourId, juce::Colour(0xff3a3a3a));
    setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff4a9eff));
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff2a2a2a));
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    setColour(juce::ComboBox::textColourId, juce::Colours::white);
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3a3a3a));
}

void CustomLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider& slider)
{
    auto radius = (float)juce::jmin(width / 2, height / 2) - 4.0f;
    auto centreX = (float)x + (float)width * 0.5f;
    auto centreY = (float)y + (float)height * 0.5f;
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    
    // Draw outer circle (background track)
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillEllipse(rx, ry, rw, rw);
    
    // Draw inner filled arc (value indicator)
    juce::Path valueArc;
    valueArc.addCentredArc(centreX, centreY, radius * 0.85f, radius * 0.85f, 0.0f,
                          rotaryStartAngle, angle, true);
    
    g.setColour(juce::Colour(0xff4a9eff));
    g.strokePath(valueArc, juce::PathStrokeType(3.5f));
    
    // Draw tick mark pointer
    juce::Path pointer;
    auto pointerLength = radius * 0.6f;
    auto pointerThickness = 3.0f;
    pointer.addRectangle(-pointerThickness * 0.5f, -radius * 0.85f, pointerThickness, pointerLength);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
    
    g.setColour(juce::Colours::white);
    g.fillPath(pointer);
    
    // Draw center dot
    g.fillEllipse(centreX - 4, centreY - 4, 8, 8);
}

//==============================================================================
// Plugin Editor Implementation
//==============================================================================

MicroglitchAudioProcessorEditor::MicroglitchAudioProcessorEditor (MicroglitchAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Set custom look and feel
    setLookAndFeel(&customLookAndFeel);
    
    // Configure Threshold Slider (dB)
    thresholdSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    thresholdSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    thresholdSlider.setSkewFactorFromMidPoint(-24.0f);
    thresholdSlider.setRange(-60.0, 0.0, 0.1);
    thresholdSlider.setValue(-24.0);
    thresholdSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(thresholdSlider);
    
    thresholdLabel.setText("Threshold", juce::dontSendNotification);
    thresholdLabel.setJustificationType(juce::Justification::centred);
    thresholdLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(thresholdLabel);
    
    // Configure Effect Type ComboBox
    effectTypeCombo.addItem("Saturation", 1);
    effectTypeCombo.addItem("Delay", 2);
    effectTypeCombo.addItem("Air", 3);
    effectTypeCombo.setSelectedId(1);
    effectTypeCombo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    effectTypeCombo.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    effectTypeCombo.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(effectTypeCombo);
    
    effectTypeLabel.setText("Effect Type", juce::dontSendNotification);
    effectTypeLabel.setJustificationType(juce::Justification::centred);
    effectTypeLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(effectTypeLabel);
    
    // Configure Amount Slider
    amountSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    amountSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    amountSlider.setTextValueSuffix("%");
    addAndMakeVisible(amountSlider);
    
    amountLabel.setText("Amount", juce::dontSendNotification);
    amountLabel.setJustificationType(juce::Justification::centred);
    amountLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(amountLabel);
    
    // Configure Release Slider
    releaseSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    releaseSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    releaseSlider.setTextValueSuffix(" ms");
    addAndMakeVisible(releaseSlider);
    
    releaseLabel.setText("Release", juce::dontSendNotification);
    releaseLabel.setJustificationType(juce::Justification::centred);
    releaseLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(releaseLabel);
    
    // Create parameter attachments
    thresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "threshold", thresholdSlider);
    
    effectTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getValueTreeState(), "effectType", effectTypeCombo);
    
    amountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "amount", amountSlider);
    
    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "release", releaseSlider);
    
    // Start timer for LED indicator (30 fps)
    startTimerHz(30);
    
    // Set editor size
    setSize(560, 360);
}

MicroglitchAudioProcessorEditor::~MicroglitchAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

//==============================================================================
void MicroglitchAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Draw gradient background
    juce::ColourGradient gradient(juce::Colour(0xff1a1a1a), 0, 0,
                                  juce::Colour(0xff0f0f0f), 0, (float)getHeight(), false);
    g.setGradientFill(gradient);
    g.fillAll();
    
    // Draw title area
    juce::Rectangle<int> titleArea(0, 0, getWidth(), 50);
    g.setColour(juce::Colour(0xff1f1f1f));
    g.fillRect(titleArea);
    
    // Draw title text
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font("Arial", 24.0f, juce::Font::bold));
    g.drawText("PeakWhisper", titleArea, juce::Justification::centred);
    
    // Draw subtitle
    g.setColour(juce::Colour(0xff888888));
    g.setFont(juce::Font("Arial", 11.0f, juce::Font::plain));
    g.drawText("Musical Peak Enhancer", titleArea.removeFromBottom(15), juce::Justification::centred);
    
    // Draw LED indicator
    juce::Rectangle<float> ledArea(getWidth() - 35.0f, 15.0f, 20.0f, 20.0f);
    
    // LED glow effect when active
    if (ledState)
    {
        g.setColour(juce::Colour(0xff00ff88).withAlpha(0.3f));
        g.fillEllipse(ledArea.expanded(4.0f));
        g.setColour(juce::Colour(0xff00ff88));
    }
    else
    {
        g.setColour(juce::Colour(0xff2a2a2a));
    }
    g.fillEllipse(ledArea);
    
    // LED outline
    g.setColour(juce::Colour(0xff3a3a3a));
    g.drawEllipse(ledArea, 1.5f);
    
    // Draw subtle divider line
    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawLine(20.0f, 55.0f, (float)getWidth() - 20.0f, 55.0f, 1.0f);
    
    // Envelope / threshold mini-graph
    auto graphArea = getLocalBounds().withTrimmedTop(getHeight() - 140).reduced(20, 10);
    g.setColour(juce::Colour(0xff141414));
    g.fillRoundedRectangle(graphArea.toFloat(), 8.0f);
    g.setColour(juce::Colour(0xff2d2d2d));
    g.drawRoundedRectangle(graphArea.toFloat(), 8.0f, 1.2f);
    
    if (! envelopeHistory.empty())
    {
        juce::Path path;
        const float height = static_cast<float>(graphArea.getHeight());
        const float width  = static_cast<float>(graphArea.getWidth());
        const int   N      = static_cast<int>(envelopeHistory.size());
        
        for (int i = 0; i < N; ++i)
        {
            const float x = graphArea.getX() + (width * static_cast<float>(i) / static_cast<float>(juce::jmax(1, N - 1)));
            const float y = graphArea.getBottom() - height * juce::jlimit(0.0f, 1.2f, envelopeHistory[(i + N - 1) % N]);
            if (i == 0) path.startNewSubPath(x, y);
            else        path.lineTo(x, y);
        }
        
        g.setColour(juce::Colour(0xff4a9eff));
        g.strokePath(path, juce::PathStrokeType(2.0f));
    }
    
    // Threshold line
    const float th = juce::jlimit(0.0f, 1.0f, displayThreshold);
    const float thY = graphArea.getBottom() - graphArea.getHeight() * th;
    g.setColour(juce::Colour(0xffee8c3a).withAlpha(0.8f));
    g.drawLine((float)graphArea.getX(), thY, (float)graphArea.getRight(), thY, 1.4f);
    g.setFont(juce::Font(12.0f));
    g.drawText("Threshold", graphArea.removeFromTop(16), juce::Justification::centredLeft, false);
}

void MicroglitchAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop(65); // Skip title area
    
    bounds.reduce(20, 10);
    
    // Reserve bottom area for graph
    auto graphArea = bounds.removeFromBottom(130);
    
    int controlHeight = 120;
    int labelHeight = 25;
    int spacing = 15;
    
    // Layout controls horizontally
    auto thresholdArea = bounds.removeFromLeft((bounds.getWidth() - spacing * 3) / 4);
    bounds.removeFromLeft(spacing);
    
    auto effectTypeArea = bounds.removeFromLeft((bounds.getWidth() - spacing * 2) / 3);
    bounds.removeFromLeft(spacing);
    
    auto amountArea = bounds.removeFromLeft((bounds.getWidth() - spacing) / 2);
    bounds.removeFromLeft(spacing);
    
    auto releaseArea = bounds;
    
    // Position Threshold controls
    thresholdLabel.setBounds(thresholdArea.removeFromTop(labelHeight));
    thresholdArea.removeFromTop(5);
    thresholdSlider.setBounds(thresholdArea.removeFromTop(controlHeight));
    
    // Position Effect Type controls (smaller, centered vertically)
    auto effectCenterArea = effectTypeArea.withSizeKeepingCentre(effectTypeArea.getWidth(), 80);
    effectTypeLabel.setBounds(effectCenterArea.removeFromTop(labelHeight));
    effectCenterArea.removeFromTop(8);
    effectTypeCombo.setBounds(effectCenterArea.removeFromTop(30));
    
    // Position Amount controls
    amountLabel.setBounds(amountArea.removeFromTop(labelHeight));
    amountArea.removeFromTop(5);
    amountSlider.setBounds(amountArea.removeFromTop(controlHeight));
    
    // Position Release controls
    releaseLabel.setBounds(releaseArea.removeFromTop(labelHeight));
    releaseArea.removeFromTop(5);
    releaseSlider.setBounds(releaseArea.removeFromTop(controlHeight));
    
}

void MicroglitchAudioProcessorEditor::timerCallback()
{
    // Pull latest envelope history and threshold for graph
    audioProcessor.getEnvelopeHistory(envelopeHistory);
    displayThreshold = audioProcessor.getDisplayThreshold();
    meterValue = audioProcessor.getMeterValue();
    
    // Update LED state based on processor activity
    ledState = audioProcessor.isEffectActive();
    
    repaint();
}
