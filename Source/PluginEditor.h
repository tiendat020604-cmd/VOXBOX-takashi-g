#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class VoxboxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VoxboxLookAndFeel() = default;

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;
};

class VoxboxVuMeter : public juce::Component
{
public:
    VoxboxVuMeter() = default;

    void setMeterState (float newMeterVal, const juce::String& newLabel);
    void paint (juce::Graphics& g) override;

private:
    float displayedVal = 0.0f;
    juce::String legendText { "COMP GR (dB)" };
};

class VoxboxAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer
{
public:
    explicit VoxboxAudioProcessorEditor (VoxboxAudioProcessor&);
    ~VoxboxAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawRackEar (juce::Graphics& g, float x, float w, float h) const;
    void drawScrew (juce::Graphics& g, float cx, float cy, float r) const;
    void drawBayScrew (juce::Graphics& g, float cx, float cy, float r) const;
    void drawMiniLed (juce::Graphics& g, float cx, float cy, float r, bool isOn, juce::Colour onCol) const;
    void drawJewelLamp (juce::Graphics& g, float cx, float cy, float r, bool isOn) const;
    void drawBayFrame (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title) const;
    void drawReadoutBezel (juce::Graphics& g, const juce::Label& lbl) const;
    void updateReadoutIfChanged (juce::Label& lbl, juce::String& cache, const juce::String& text);

    VoxboxAudioProcessor& audioProcessor;
    VoxboxLookAndFeel lookAndFeel;

    VoxboxVuMeter vuMeter;

    // Preamp controls
    juce::Slider driveSlider;
    juce::Slider hpfSlider;
    juce::ToggleButton phaseToggle;

    // Meter selector
    juce::Slider meterModeSlider;

    // Output controls
    juce::Slider outputSlider;
    juce::ToggleButton bypassToggle;

    // Opto Comp controls
    juce::Slider compSlider;
    juce::Slider compARSlider;
    juce::ToggleButton compInToggle;

    // Passive EQ controls
    juce::Slider eqLowSlider;
    juce::Slider eqMidSlider;
    juce::Slider eqMidFreqSlider;
    juce::Slider eqAirSlider;
    juce::ToggleButton eqInToggle;

    // De-Esser controls
    juce::Slider deEssSlider;
    juce::Slider deEssFreqSlider;
    juce::ToggleButton deEssInToggle;

    // Value readout labels
    juce::Label driveLbl, hpfLbl, outputLbl, meterModeLbl;
    juce::Label compLbl, compARLbl;
    juce::Label eqLowLbl, eqMidLbl, eqMidFreqLbl, eqAirLbl;
    juce::Label deEssLbl, deEssFreqLbl;

    // Attachments (destroyed BEFORE components)
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SA> driveAtt, hpfAtt, meterModeAtt, outputAtt;
    std::unique_ptr<SA> compAtt, compARAtt;
    std::unique_ptr<SA> eqLowAtt, eqMidAtt, eqMidFreqAtt, eqAirAtt;
    std::unique_ptr<SA> deEssAtt, deEssFreqAtt;

    std::unique_ptr<BA> phaseAtt, bypassAtt, compInAtt, eqInAtt, deEssInAtt;

    // Cached UI state
    float smoothedMeterVal = 0.0f;
    int   lastMeterMode    = -1;
    bool  lastBypass       = false;
    bool  lastPhase        = false;
    bool  lastCompIn       = true;
    bool  lastEqIn         = true;
    bool  lastDeEssIn      = true;

    juce::String cDrive, cHpf, cOutput, cMeter, cComp, cCompAR;
    juce::String cEqLow, cEqMid, cEqMidFreq, cEqAir, cDeEss, cDeEssFreq;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxboxAudioProcessorEditor)
};
