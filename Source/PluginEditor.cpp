#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

// ==============================================================================
// Custom LookAndFeel (Crimson & Brushed Gunmetal Series)
// ==============================================================================
void VoxboxLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPosProportional, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float outerRadius = juce::jmin (width, height) * 0.37f;
    const bool isStepped = (slider.getInterval() >= 1.0 && slider.getMaximum() <= 6.0);
    const bool isBipolar = (! isStepped && slider.getMinimum() < 0.0
                            && std::abs (slider.getMinimum() + slider.getMaximum()) < 0.05);
    const int numTicks = isStepped
                             ? (static_cast<int> (std::round (slider.getMaximum() - slider.getMinimum())) + 1)
                             : 11;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle track & glowing LED indicator arc around the knob
    if (! isStepped)
    {
        const float arcRadius = outerRadius + 5.2f;
        juce::Path trackArc;
        trackArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f,
                                rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xFF15181C));
        g.strokePath (trackArc, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xFF434A53));
        g.strokePath (trackArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));

        const float arcStart = isBipolar
                                   ? (rotaryStartAngle + 0.5f * (rotaryEndAngle - rotaryStartAngle))
                                   : rotaryStartAngle;
        if (std::abs (angle - arcStart) > 0.02f)
        {
            const float lo = juce::jmin (arcStart, angle);
            const float hi = juce::jmax (arcStart, angle);
            juce::Path valArc;
            valArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, lo, hi, true);
            g.setColour (juce::Colour (0xFFE52A3A).withAlpha (0.35f));
            g.strokePath (valArc, juce::PathStrokeType (5.2f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
            g.setColour (juce::Colour (0xFFFF3E4E));
            g.strokePath (valArc, juce::PathStrokeType (2.3f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
        }
    }

    // Precision silver/crimson radial scale ticks
    for (int i = 0; i < numTicks; ++i)
    {
        const float frac = (numTicks > 1) ? (static_cast<float> (i) / static_cast<float> (numTicks - 1)) : 0.5f;
        const float ta = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        const bool major = isStepped || (i == 0 || i == numTicks - 1 || i == numTicks / 2);
        const float r1 = outerRadius + (isStepped ? 4.0f : 7.0f);
        const float r2 = outerRadius + (isStepped ? 9.4f : (major ? 10.3f : 9.0f));
        const bool isCenter = (isBipolar && i == numTicks / 2);
        const bool isActiveStep = isStepped && (std::abs (frac - sliderPosProportional) < 0.05f);

        juce::Colour tickCol = isActiveStep ? juce::Colour (0xFFFF4655)
                             : isCenter     ? juce::Colour (0xFFFF5967)
                             : major        ? juce::Colour (0xFFD8DFE6)
                                            : juce::Colour (0xFF8B949E);
        g.setColour (tickCol.withAlpha (major || isActiveStep ? 0.95f : 0.72f));
        g.drawLine (cx + std::sin (ta) * r1, cy - std::cos (ta) * r1,
                    cx + std::sin (ta) * r2, cy - std::cos (ta) * r2,
                    (major || isActiveStep) ? 1.8f : 1.0f);
    }

    // Soft cast shadow on gunmetal bay
    g.setColour (juce::Colours::black.withAlpha (0.48f));
    g.fillEllipse (cx - outerRadius + 1.5f, cy - outerRadius + 4.0f,
                   outerRadius * 2.0f, outerRadius * 2.0f);

    // Outer gunmetal-silver machined collar
    juce::ColourGradient collarGrad (juce::Colour (0xFF6B737D), cx - outerRadius, cy - outerRadius,
                                     juce::Colour (0xFF14171B), cx + outerRadius, cy + outerRadius, false);
    g.setGradientFill (collarGrad);
    g.fillEllipse (cx - outerRadius, cy - outerRadius, outerRadius * 2.0f, outerRadius * 2.0f);

    // Fluted obsidian skirt
    const float bodyRadius = outerRadius * 0.87f;
    if (outerRadius >= 20.0f)
    {
        constexpr int flutes = 16;
        g.setColour (juce::Colour (0xFF0A0C0F).withAlpha (0.72f));
        for (int i = 0; i < flutes; ++i)
        {
            const float a = angle + (juce::MathConstants<float>::twoPi * i) / flutes;
            const float fx = cx + std::sin (a) * (outerRadius * 0.93f);
            const float fy = cy - std::cos (a) * (outerRadius * 0.93f);
            g.fillEllipse (fx - 1.5f, fy - 1.5f, 3.0f, 3.0f);
        }
    }

    // Matte dark charcoal knob body
    juce::ColourGradient faceGrad (juce::Colour (0xFF3A4048), cx - bodyRadius * 0.55f, cy - bodyRadius * 0.65f,
                                   juce::Colour (0xFF0E1013), cx + bodyRadius * 0.65f, cy + bodyRadius * 0.65f, true);
    g.setGradientFill (faceGrad);
    g.fillEllipse (cx - bodyRadius, cy - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);

    // Crisp crimson / silver anodized inner ring
    g.setColour (isStepped ? juce::Colour (0xFFE33240).withAlpha (0.85f)
                           : juce::Colour (0xFFB0B8C2).withAlpha (0.38f));
    g.drawEllipse (cx - bodyRadius + 1.4f, cy - bodyRadius + 1.4f,
                   (bodyRadius - 1.4f) * 2.0f, (bodyRadius - 1.4f) * 2.0f, isStepped ? 1.5f : 1.0f);

    // Brushed titanium silver center cap
    const float capRadius = bodyRadius * (isStepped ? 0.36f : 0.43f);
    juce::ColourGradient capGrad (isStepped ? juce::Colour (0xFF7D8690) : juce::Colour (0xFFECEFF2),
                                  cx - capRadius, cy - capRadius,
                                  isStepped ? juce::Colour (0xFF394048) : juce::Colour (0xFF7E8791),
                                  cx + capRadius, cy + capRadius, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f, 0.8f);

    // High-contrast indicator bar + crimson nose tip
    juce::Path pointer;
    const float pw = juce::jmax (2.2f, outerRadius * 0.11f);
    pointer.addRoundedRectangle (-pw * 0.5f, -bodyRadius * 0.93f, pw, bodyRadius * 0.50f, pw * 0.4f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (isStepped ? juce::Colour (0xFFFF4655) : juce::Colour (0xFFF4F7FA));
    g.fillPath (pointer);

    if (! isStepped)
    {
        const float dotR = juce::jmax (1.6f, pw * 0.46f);
        const float dx = cx + std::sin (angle) * (bodyRadius * 0.80f);
        const float dy = cy - std::cos (angle) * (bodyRadius * 0.80f);
        g.setColour (juce::Colour (0xFFFF3647));
        g.fillEllipse (dx - dotR, dy - dotR, dotR * 2.0f, dotR * 2.0f);
    }
}

void VoxboxLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const bool isOn = button.getToggleState();

    // Base shadow
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - 10.5f, cy - 8.5f, 21.0f, 21.0f);

    // Machined brushed steel hex collar
    juce::ColourGradient nutGrad (juce::Colour (0xFFE9EDF1), cx - 10.0f, cy - 10.0f,
                                  juce::Colour (0xFF5D656F), cx + 10.0f, cy + 10.0f, false);
    g.setGradientFill (nutGrad);
    g.fillEllipse (cx - 10.0f, cy - 10.0f, 20.0f, 20.0f);

    // Recessed socket
    g.setColour (juce::Colour (0xFF14171B));
    g.fillEllipse (cx - 6.6f, cy - 6.6f, 13.2f, 13.2f);

    // Chrome toggle bat (UP when true, DOWN when false)
    const float tipY = isOn ? (cy - 13.5f) : (cy + 13.5f);
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.drawLine (cx + 1.5f, cy + 1.5f, cx + 1.5f, tipY + 1.5f, 4.4f);

    g.setColour (shouldDrawButtonAsHighlighted ? juce::Colours::white : juce::Colour (0xFFD3DAE0));
    g.drawLine (cx, cy, cx, tipY, 4.0f);

    const float tipR = 4.6f;
    juce::ColourGradient tipGrad (juce::Colours::white, cx - 2.0f, tipY - 2.0f,
                                  juce::Colour (0xFF6B737D), cx + tipR, tipY + tipR, true);
    g.setGradientFill (tipGrad);
    g.fillEllipse (cx - tipR, tipY - tipR, tipR * 2.0f, tipR * 2.0f);

    // Subtle crimson band at toggle tip when engaged
    if (isOn)
    {
        g.setColour (juce::Colour (0xFFE6303F).withAlpha (0.75f));
        g.drawEllipse (cx - tipR, tipY - tipR, tipR * 2.0f, tipR * 2.0f, 0.9f);
    }
}

// ==============================================================================
// Vintage Illuminated Backlit VU Meter (Charcoal Bezel + Silver Chamfer + Warm Dial)
// ==============================================================================
void VoxboxVuMeter::setMeterState (float newMeterVal, const juce::String& newLabel)
{
    const float clamped = juce::jlimit (-20.0f, 3.0f, newMeterVal);
    if (std::abs (clamped - displayedVal) > 0.02f || newLabel != legendText)
    {
        displayedVal = clamped;
        legendText = newLabel;
        repaint();
    }
}

void VoxboxVuMeter::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Recessed panel drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.48f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 3.0f), 9.0f);

    // Brushed gunmetal outer bezel
    juce::ColourGradient bezelGrad (juce::Colour (0xFF394048), 0.0f, 0.0f,
                                    juce::Colour (0xFF14171B), 0.0f, bounds.getHeight(), false);
    g.setGradientFill (bezelGrad);
    g.fillRoundedRectangle (bounds, 9.0f);

    // Machined brushed silver outer rim + crimson hairline inner accent
    g.setColour (juce::Colour (0xFFB5BDC6).withAlpha (0.78f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 8.5f, 1.3f);

    // Tiny corner mounting rivets on VU bezel
    auto drawRivet = [&g] (float rx, float ry)
    {
        g.setColour (juce::Colour (0xFF111418));
        g.fillEllipse (rx - 2.6f, ry - 2.6f, 5.2f, 5.2f);
        g.setColour (juce::Colour (0xFFB4BDC7));
        g.fillEllipse (rx - 1.8f, ry - 1.8f, 3.6f, 3.6f);
    };
    drawRivet (bounds.getX() + 7.5f, bounds.getY() + 7.5f);
    drawRivet (bounds.getRight() - 7.5f, bounds.getY() + 7.5f);
    drawRivet (bounds.getX() + 7.5f, bounds.getBottom() - 7.5f);
    drawRivet (bounds.getRight() - 7.5f, bounds.getBottom() - 7.5f);

    // Warm champagne/ivory backlit dial window
    const auto dial = bounds.reduced (11.0f, 10.0f).withTrimmedBottom (10.0f);
    g.saveState();
    juce::Path clipPath;
    clipPath.addRoundedRectangle (dial, 5.0f);
    g.reduceClipRegion (clipPath);

    juce::ColourGradient dialGrad (juce::Colour (0xFFFFF4D6), dial.getCentreX(), dial.getY() + dial.getHeight() * 0.34f,
                                   juce::Colour (0xFFD9B87A), dial.getCentreX(), dial.getBottom() + 20.0f, true);
    g.setGradientFill (dialGrad);
    g.fillRect (dial);

    // Non-linear analog VU scale geometry
    const float pivotX = dial.getCentreX();
    const float pivotY = dial.getBottom() + 30.0f;
    const float arcRadius = dial.getHeight() + 3.0f;

    auto valToAngle = [] (float v) -> float
    {
        constexpr int n = 8;
        constexpr float vals[n]   = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f,  0.0f,  3.0f };
        constexpr float angles[n] = { -0.74f, -0.49f, -0.31f, -0.14f, 0.03f, 0.21f, 0.35f, 0.62f };

        if (v <= vals[0]) return angles[0];
        if (v >= vals[n - 1]) return angles[n - 1];
        for (int i = 0; i < n - 1; ++i)
        {
            if (v >= vals[i] && v <= vals[i + 1])
                return angles[i] + ((v - vals[i]) / (vals[i + 1] - vals[i])) * (angles[i + 1] - angles[i]);
        }
        return angles[6];
    };

    juce::Path blackArc;
    blackArc.addCentredArc (pivotX, pivotY, arcRadius, arcRadius, 0.0f,
                            valToAngle (-20.0f), valToAngle (0.0f), true);
    g.setColour (juce::Colour (0xFF261F17));
    g.strokePath (blackArc, juce::PathStrokeType (1.8f));

    juce::Path redArc;
    redArc.addCentredArc (pivotX, pivotY, arcRadius, arcRadius, 0.0f,
                          valToAngle (0.0f), valToAngle (3.0f), true);
    g.setColour (juce::Colour (0xFFCE202E));
    g.strokePath (redArc, juce::PathStrokeType (3.2f));

    const struct Tick { float val; const char* label; bool red; } ticks[] = {
        { -20.0f, "20", false },
        { -10.0f, "10", false },
        {  -7.0f, "7",  false },
        {  -5.0f, "5",  false },
        {  -3.0f, "3",  false },
        {  -1.0f, "1",  false },
        {   0.0f, "0",  false },
        {   3.0f, "+3", true  }
    };

    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    for (const auto& t : ticks)
    {
        const float a = valToAngle (t.val);
        const float x1 = pivotX + std::sin (a) * (arcRadius - 4.0f);
        const float y1 = pivotY - std::cos (a) * (arcRadius - 4.0f);
        const float x2 = pivotX + std::sin (a) * (arcRadius + 7.0f);
        const float y2 = pivotY - std::cos (a) * (arcRadius + 7.0f);

        g.setColour (t.red ? juce::Colour (0xFFCE202E) : juce::Colour (0xFF261F17));
        g.drawLine (x1, y1, x2, y2, t.val == 0.0f ? 2.2f : 1.5f);

        const float lx = pivotX + std::sin (a) * (arcRadius - 17.0f);
        const float ly = pivotY - std::cos (a) * (arcRadius - 17.0f);
        g.drawText (t.label, static_cast<int> (lx - 14.0f), static_cast<int> (ly - 8.0f),
                    28, 16, juce::Justification::centred);
    }

    // Center legend text
    g.setColour (juce::Colour (0xFF3A2D1F));
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText (legendText, static_cast<int> (dial.getX()), static_cast<int> (dial.getCentreY() + 18.0f),
                static_cast<int> (dial.getWidth()), 15, juce::Justification::centred);

    // Needle shadow & sharp crimson-tipped blade
    const float na = valToAngle (displayedVal);
    const float tipLen = arcRadius + 6.5f;

    g.setColour (juce::Colour (0xFF42311A).withAlpha (0.30f));
    g.drawLine (pivotX + 2.8f, pivotY + 2.0f,
                pivotX + 2.8f + std::sin (na) * tipLen, pivotY + 2.0f - std::cos (na) * tipLen, 2.0f);

    const float nx = pivotX + std::sin (na) * tipLen;
    const float ny = pivotY - std::cos (na) * tipLen;
    g.setColour (juce::Colour (0xFF1B1612));
    g.drawLine (pivotX, pivotY, nx, ny, 2.0f);

    g.setColour (juce::Colour (0xFFD82432));
    g.drawLine (pivotX + std::sin (na) * (tipLen - 16.0f),
                pivotY - std::cos (na) * (tipLen - 16.0f), nx, ny, 2.3f);

    // Dark recessed needle hood / pivot cap along bottom center
    g.setColour (juce::Colour (0xFF171A1F));
    g.fillEllipse (dial.getCentreX() - 26.0f, dial.getBottom() - 11.0f, 52.0f, 24.0f);
    g.setColour (juce::Colour (0xFFCE202E));
    g.drawEllipse (dial.getCentreX() - 26.0f, dial.getBottom() - 11.0f, 52.0f, 24.0f, 1.0f);

    // Glass reflection sheen
    juce::ColourGradient glassGrad (juce::Colours::white.withAlpha (0.24f), dial.getX(), dial.getY(),
                                    juce::Colours::white.withAlpha (0.0f), dial.getX(), dial.getCentreY(), false);
    g.setGradientFill (glassGrad);
    g.fillRect (dial.withHeight (dial.getHeight() * 0.44f));

    g.setColour (juce::Colours::black.withAlpha (0.42f));
    g.drawRoundedRectangle (dial.reduced (0.5f), 5.0f, 3.0f);
    g.restoreState();

    // Crimson hairline accent & crisp nameplate etched along lower bezel strip
    g.setColour (juce::Colour (0xFFC82230));
    g.fillRect (bounds.getX() + 14.0f, bounds.getBottom() - 18.0f, bounds.getWidth() - 28.0f, 1.2f);
    g.setColour (juce::Colour (0xFFD5DCE3));
    g.setFont (juce::Font (juce::FontOptions (8.8f, juce::Font::bold)));
    g.drawText ("TAKASHI.G AUDIO  |  PRECISION VU",
                static_cast<int> (bounds.getX()), static_cast<int> (bounds.getBottom() - 17.0f),
                static_cast<int> (bounds.getWidth()), 14, juce::Justification::centred);
}

// ==============================================================================
// VoxboxAudioProcessorEditor (Crimson Anodized & Brushed Gunmetal Edition)
// ==============================================================================
VoxboxAudioProcessorEditor::VoxboxAudioProcessorEditor (VoxboxAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (vuMeter);

    auto setupKnob = [this] (juce::Slider& s, const char* tip)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
        s.setTooltip (tip);
        addAndMakeVisible (s);
    };

    auto setupToggle = [this] (juce::ToggleButton& b)
    {
        b.setButtonText ({});
        b.onClick = [this] { repaint(); };
        addAndMakeVisible (b);
    };

    auto setupReadout = [this] (juce::Label& lbl)
    {
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        lbl.setColour (juce::Label::textColourId, juce::Colour (0xFFEDF2F7));
        lbl.setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (lbl);
    };

    // Preamp
    setupKnob (driveSlider, "Tube preamp input drive (-12 to +24 dB)");
    setupKnob (hpfSlider, "High-pass filter (OFF / 80 Hz / 120 Hz)");
    setupToggle (phaseToggle);

    // Meter selector
    setupKnob (meterModeSlider, "VU meter display (GR / DE-ESS / OUT)");

    // Output
    setupKnob (outputSlider, "Final output trim (-24 to +12 dB)");
    setupToggle (bypassToggle);

    // Optical Compressor
    setupKnob (compSlider, "Optical compression amount (0 to 100%)");
    setupKnob (compARSlider, "Attack/Release program (1 Fast to 5 Slow)");
    setupToggle (compInToggle);

    // Passive 3-Band EQ
    setupKnob (eqLowSlider, "Low shelf EQ at 100 Hz (-10 to +10 dB)");
    setupKnob (eqMidSlider, "Musical mid bell EQ (-10 to +10 dB)");
    setupKnob (eqMidFreqSlider, "Mid band frequency (1.5 / 3.0 / 5.0 kHz)");
    setupKnob (eqAirSlider, "Silky high shelf Air EQ at 12 kHz (-10 to +10 dB)");
    setupToggle (eqInToggle);

    // De-Esser
    setupKnob (deEssSlider, "Dynamic sibilance reduction (0 to 100%)");
    setupKnob (deEssFreqSlider, "De-Esser center frequency (4 to 10 kHz)");
    setupToggle (deEssInToggle);

    // Readouts
    setupReadout (driveLbl);
    setupReadout (hpfLbl);
    setupReadout (meterModeLbl);
    setupReadout (outputLbl);
    setupReadout (compLbl);
    setupReadout (compARLbl);
    setupReadout (eqLowLbl);
    setupReadout (eqMidLbl);
    setupReadout (eqMidFreqLbl);
    setupReadout (eqAirLbl);
    setupReadout (deEssLbl);
    setupReadout (deEssFreqLbl);

    // Attachments
    driveAtt     = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kDriveId, driveSlider);
    hpfAtt       = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kHpfModeId, hpfSlider);
    phaseAtt     = std::make_unique<BA> (audioProcessor.apvts, VoxboxAudioProcessor::kPhaseInvId, phaseToggle);
    meterModeAtt = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kMeterModeId, meterModeSlider);
    outputAtt    = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kOutputGainId, outputSlider);
    bypassAtt    = std::make_unique<BA> (audioProcessor.apvts, VoxboxAudioProcessor::kBypassId, bypassToggle);

    compAtt      = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kCompAmountId, compSlider);
    compARAtt    = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kCompARModeId, compARSlider);
    compInAtt    = std::make_unique<BA> (audioProcessor.apvts, VoxboxAudioProcessor::kCompInId, compInToggle);

    eqLowAtt     = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kEqLowId, eqLowSlider);
    eqMidAtt     = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kEqMidId, eqMidSlider);
    eqMidFreqAtt = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kEqMidFreqId, eqMidFreqSlider);
    eqAirAtt     = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kEqAirId, eqAirSlider);
    eqInAtt      = std::make_unique<BA> (audioProcessor.apvts, VoxboxAudioProcessor::kEqInId, eqInToggle);

    deEssAtt     = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kDeEssAmtId, deEssSlider);
    deEssFreqAtt = std::make_unique<SA> (audioProcessor.apvts, VoxboxAudioProcessor::kDeEssFreqId, deEssFreqSlider);
    deEssInAtt   = std::make_unique<BA> (audioProcessor.apvts, VoxboxAudioProcessor::kDeEssInId, deEssInToggle);

    setSize (940, 428);
    startTimerHz (30);
}

VoxboxAudioProcessorEditor::~VoxboxAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxboxAudioProcessorEditor::updateReadoutIfChanged (juce::Label& lbl, juce::String& cache, const juce::String& text)
{
    if (text != cache)
    {
        cache = text;
        lbl.setText (text, juce::dontSendNotification);
    }
}

void VoxboxAudioProcessorEditor::timerCallback()
{
    const int mMode = juce::jlimit (0, 2, static_cast<int> (std::round (meterModeSlider.getValue())));
    float targetMeter = 0.0f;
    juce::String legend;

    if (mMode == 0)
    {
        targetMeter = -audioProcessor.getCompGrDb();
        legend = "COMP GR (dB)";
    }
    else if (mMode == 1)
    {
        targetMeter = -audioProcessor.getDeEssGrDb();
        legend = "DE-ESS (dB)";
    }
    else
    {
        targetMeter = audioProcessor.getOutputVuDb();
        legend = "OUTPUT VU";
    }

    if (mMode != lastMeterMode)
    {
        lastMeterMode = mMode;
        smoothedMeterVal = targetMeter;
    }
    else
    {
        const float coeff = (std::abs (targetMeter) > std::abs (smoothedMeterVal)) ? 0.42f : 0.16f;
        smoothedMeterVal += (targetMeter - smoothedMeterVal) * coeff;
    }

    vuMeter.setMeterState (smoothedMeterVal, legend);

    auto fmtDb = [] (float v) -> juce::String
    {
        return (v >= 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
    };

    updateReadoutIfChanged (driveLbl, cDrive, fmtDb (static_cast<float> (driveSlider.getValue())));

    const int hpfIdx = juce::jlimit (0, 2, static_cast<int> (std::round (hpfSlider.getValue())));
    const char* hpfNames[3] = { "OFF", "80 Hz", "120 Hz" };
    updateReadoutIfChanged (hpfLbl, cHpf, hpfNames[hpfIdx]);

    const char* mNames[3] = { "GR", "DE-ESS", "OUT" };
    updateReadoutIfChanged (meterModeLbl, cMeter, mNames[mMode]);

    updateReadoutIfChanged (outputLbl, cOutput, fmtDb (static_cast<float> (outputSlider.getValue())));

    updateReadoutIfChanged (compLbl, cComp, juce::String (static_cast<int> (std::round (compSlider.getValue()))) + " %");
    const int arIdx = juce::jlimit (0, 4, static_cast<int> (std::round (compARSlider.getValue())));
    const char* arNames[5] = { "1: FAST", "2: MED-F", "3: MED", "4: SMOOTH", "5: SLOW" };
    updateReadoutIfChanged (compARLbl, cCompAR, arNames[arIdx]);

    updateReadoutIfChanged (eqLowLbl, cEqLow, fmtDb (static_cast<float> (eqLowSlider.getValue())));
    updateReadoutIfChanged (eqMidLbl, cEqMid, fmtDb (static_cast<float> (eqMidSlider.getValue())));
    const int midIdx = juce::jlimit (0, 2, static_cast<int> (std::round (eqMidFreqSlider.getValue())));
    const char* midNames[3] = { "1.5 kHz", "3.0 kHz", "5.0 kHz" };
    updateReadoutIfChanged (eqMidFreqLbl, cEqMidFreq, midNames[midIdx]);
    updateReadoutIfChanged (eqAirLbl, cEqAir, fmtDb (static_cast<float> (eqAirSlider.getValue())));

    updateReadoutIfChanged (deEssLbl, cDeEss, juce::String (static_cast<int> (std::round (deEssSlider.getValue()))) + " %");
    const float dfKhz = static_cast<float> (deEssFreqSlider.getValue()) * 0.001f;
    updateReadoutIfChanged (deEssFreqLbl, cDeEssFreq, juce::String (dfKhz, 1) + " kHz");

    const bool b  = bypassToggle.getToggleState();
    const bool ph = phaseToggle.getToggleState();
    const bool ci = compInToggle.getToggleState();
    const bool ei = eqInToggle.getToggleState();
    const bool di = deEssInToggle.getToggleState();
    if (b != lastBypass || ph != lastPhase || ci != lastCompIn || ei != lastEqIn || di != lastDeEssIn)
    {
        lastBypass = b;
        lastPhase = ph;
        lastCompIn = ci;
        lastEqIn = ei;
        lastDeEssIn = di;
        repaint();
    }
}

void VoxboxAudioProcessorEditor::drawRackEar (juce::Graphics& g, float x, float w, float h) const
{
    juce::ColourGradient earGrad (juce::Colour (0xFF394048), x, 0.0f,
                                  juce::Colour (0xFF1A1E23), x + w, 0.0f, false);
    g.setGradientFill (earGrad);
    g.fillRect (x, 0.0f, w, h);

    // Subtle vertical brushed sheen
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.fillRect (x + 2.0f, 0.0f, 1.5f, h);

    // Recessed rack-mount slots (top & bottom)
    const float slotYs[2] = { 76.0f, h - 88.0f };
    for (float sy : slotYs)
    {
        g.setColour (juce::Colour (0xFF0A0C0F));
        g.fillRoundedRectangle (x + 5.0f, sy, w - 10.0f, 12.0f, 6.0f);
        g.setColour (juce::Colour (0xFF6B737D).withAlpha (0.6f));
        g.drawRoundedRectangle (x + 5.0f, sy, w - 10.0f, 12.0f, 6.0f, 0.9f);
        drawScrew (g, x + w * 0.5f, sy + 6.0f, 5.2f);
    }
}

void VoxboxAudioProcessorEditor::drawScrew (juce::Graphics& g, float cx, float cy, float r) const
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (cx - r + 0.8f, cy - r + 1.2f, r * 2.0f, r * 2.0f);

    juce::ColourGradient metal (juce::Colour (0xFFE9EEF3), cx - r, cy - r,
                                juce::Colour (0xFF4F5761), cx + r, cy + r, false);
    g.setGradientFill (metal);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xFF20252B));
    g.drawLine (cx - r * 0.52f, cy - r * 0.18f, cx + r * 0.52f, cy + r * 0.18f, 1.4f);
    g.drawLine (cx - r * 0.18f, cy + r * 0.52f, cx + r * 0.18f, cy - r * 0.52f, 1.4f);
}

void VoxboxAudioProcessorEditor::drawBayScrew (juce::Graphics& g, float cx, float cy, float r) const
{
    g.setColour (juce::Colour (0xFF0E1013));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xFF9EA6B0));
    g.fillEllipse (cx - r * 0.72f, cy - r * 0.72f, r * 1.44f, r * 1.44f);
}

void VoxboxAudioProcessorEditor::drawMiniLed (juce::Graphics& g, float cx, float cy, float r,
                                              bool isOn, juce::Colour onCol) const
{
    if (isOn)
    {
        juce::ColourGradient halo (onCol.withAlpha (0.55f), cx, cy,
                                   onCol.withAlpha (0.0f), cx + r * 2.8f, cy, true);
        g.setGradientFill (halo);
        g.fillEllipse (cx - r * 2.8f, cy - r * 2.8f, r * 5.6f, r * 5.6f);
    }

    g.setColour (juce::Colour (0xFF14171B));
    g.fillEllipse (cx - r - 1.4f, cy - r - 1.4f, (r + 1.4f) * 2.0f, (r + 1.4f) * 2.0f);
    g.setColour (juce::Colour (0xFF7D858F).withAlpha (0.7f));
    g.drawEllipse (cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f, 0.8f);

    if (isOn)
    {
        juce::ColourGradient core (juce::Colour (0xFFFFEBEB), cx - r * 0.25f, cy - r * 0.25f,
                                   onCol, cx + r * 0.7f, cy + r * 0.7f, true);
        g.setGradientFill (core);
    }
    else
    {
        g.setColour (juce::Colour (0xFF332729));
    }
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
}

void VoxboxAudioProcessorEditor::drawJewelLamp (juce::Graphics& g, float cx, float cy, float r, bool isOn) const
{
    if (isOn)
    {
        juce::ColourGradient glow (juce::Colour (0xFFFF4D3D).withAlpha (0.62f), cx, cy,
                                   juce::Colour (0xFFFF4D3D).withAlpha (0.0f), cx + r * 3.0f, cy, true);
        g.setGradientFill (glow);
        g.fillEllipse (cx - r * 3.0f, cy - r * 3.0f, r * 6.0f, r * 6.0f);
    }

    // Brushed chrome stepped bezel
    juce::ColourGradient bezel (juce::Colour (0xFFF2F5F8), cx - r - 4.0f, cy - r - 4.0f,
                                juce::Colour (0xFF4C545E), cx + r + 4.0f, cy + r + 4.0f, false);
    g.setGradientFill (bezel);
    g.fillEllipse (cx - r - 3.6f, cy - r - 3.6f, (r + 3.6f) * 2.0f, (r + 3.6f) * 2.0f);

    g.setColour (juce::Colour (0xFF15181C));
    g.fillEllipse (cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f);

    if (isOn)
    {
        juce::ColourGradient lamp (juce::Colour (0xFFFFF2CF), cx - r * 0.25f, cy - r * 0.30f,
                                   juce::Colour (0xFFD11F2E), cx + r * 0.72f, cy + r * 0.72f, true);
        g.setGradientFill (lamp);
    }
    else
    {
        juce::ColourGradient lamp (juce::Colour (0xFF5A2529), cx - r * 0.25f, cy - r * 0.25f,
                                   juce::Colour (0xFF211012), cx + r * 0.75f, cy + r * 0.75f, true);
        g.setGradientFill (lamp);
    }
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
}

void VoxboxAudioProcessorEditor::drawBayFrame (juce::Graphics& g, juce::Rectangle<float> area,
                                               const juce::String& title) const
{
    // Deep recessed drop shadow on crimson aluminum
    g.setColour (juce::Colours::black.withAlpha (0.40f));
    g.fillRoundedRectangle (area.translated (0.0f, 3.0f), 8.0f);

    // Brushed slate-gunmetal recessed plate
    juce::ColourGradient plateGrad (juce::Colour (0xFF333941), area.getX(), area.getY(),
                                    juce::Colour (0xFF1F2329), area.getX(), area.getBottom(), false);
    g.setGradientFill (plateGrad);
    g.fillRoundedRectangle (area, 8.0f);

    // Machined brushed silver-grey rim
    g.setColour (juce::Colour (0xFF9EA6B0).withAlpha (0.58f));
    g.drawRoundedRectangle (area, 8.0f, 1.2f);

    // Top bay header strip
    const auto ribbon = area.withHeight (24.0f);
    g.setColour (juce::Colour (0xFF181B20));
    g.fillRoundedRectangle (ribbon.getX() + 0.5f, ribbon.getY() + 0.5f,
                            ribbon.getWidth() - 1.0f, ribbon.getHeight(), 7.5f);
    g.fillRect (ribbon.getX() + 0.5f, ribbon.getCentreY(), ribbon.getWidth() - 1.0f, ribbon.getHeight() * 0.5f);

    // Crimson racing pinstripe under bay header
    g.setColour (juce::Colour (0xFFD92635));
    g.fillRect (ribbon.getX() + 1.0f, ribbon.getBottom() - 1.5f, ribbon.getWidth() - 2.0f, 2.0f);

    // Subtle mounting rivets at bottom corners of bay plate
    drawBayScrew (g, area.getX() + 8.0f, area.getBottom() - 6.5f, 2.0f);
    drawBayScrew (g, area.getRight() - 8.0f, area.getBottom() - 6.5f, 2.0f);

    // Crisp silver bay title
    g.setColour (juce::Colour (0xFFF0F4F8));
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText (title, ribbon.toNearestInt(), juce::Justification::centred);
}

void VoxboxAudioProcessorEditor::drawReadoutBezel (juce::Graphics& g, const juce::Label& lbl) const
{
    const auto r = lbl.getBounds().toFloat();
    g.setColour (juce::Colour (0xFF121519));
    g.fillRoundedRectangle (r, 3.5f);
    g.setColour (juce::Colour (0xFF555E68));
    g.drawRoundedRectangle (r, 3.5f, 0.9f);
}

void VoxboxAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float w = static_cast<float> (getWidth());
    const float h = static_cast<float> (getHeight());

    // Rich Crimson Anodized Brushed Aluminum Faceplate
    juce::ColourGradient bgGrad (juce::Colour (0xFFB41E2A), 0.0f, 0.0f,
                                 juce::Colour (0xFF5C0C14), 0.0f, h, false);
    bgGrad.addColour (0.45, juce::Colour (0xFF8C1620));
    g.setGradientFill (bgGrad);
    g.fillAll();

    // Subtle metallic horizontal catchlight glow centered behind VU meter
    juce::ColourGradient spot (juce::Colour (0xFFE03A47).withAlpha (0.20f), w * 0.5f, 125.0f,
                               juce::Colour (0xFFE03A47).withAlpha (0.0f), w * 0.5f, 360.0f, true);
    g.setGradientFill (spot);
    g.fillRect (26.0f, 42.0f, w - 52.0f, h - 70.0f);

    // Fine brushed aluminum grain lines
    for (int y = 42; y < static_cast<int> (h) - 28; y += 2)
    {
        const float alpha = ((y * 37) % 11 < 5) ? 0.032f : 0.020f;
        g.setColour (((y / 2) % 2 == 0) ? juce::Colours::white.withAlpha (alpha)
                                        : juce::Colours::black.withAlpha (alpha * 1.4f));
        g.drawHorizontalLine (y, 26.0f, w - 26.0f);
    }

    // Left & Right brushed gunmetal rack ears
    drawRackEar (g, 0.0f, 26.0f, h);
    drawRackEar (g, w - 26.0f, 26.0f, h);

    // Vertical silver bevel seams between rack ears and crimson chassis
    g.setColour (juce::Colour (0xFFADB6C0).withAlpha (0.65f));
    g.drawVerticalLine (26, 0.0f, h);
    g.drawVerticalLine (static_cast<int> (w) - 27, 0.0f, h);

    // Brushed Graphite Top Header Bar
    juce::ColourGradient hdrGrad (juce::Colour (0xFF2B3037), 0.0f, 0.0f,
                                  juce::Colour (0xFF14171B), 0.0f, 42.0f, false);
    g.setGradientFill (hdrGrad);
    g.fillRect (26.0f, 0.0f, w - 52.0f, 42.0f);

    // Crimson racing line separating header from anodized faceplate
    g.setColour (juce::Colour (0xFFE52A3A));
    g.fillRect (26.0f, 42.0f, w - 52.0f, 2.5f);

    g.setColour (juce::Colour (0xFFF2F5F8));
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("TAKASHI.G AUDIO", 44, 0, 230, 42, juce::Justification::centredLeft);

    // Subtle crimson accent bars flanking centered VOXBOX logo
    g.setColour (juce::Colour (0xFFE52A3A));
    g.fillRect (392.0f, 20.0f, 22.0f, 2.2f);
    g.fillRect (526.0f, 20.0f, 22.0f, 2.2f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (19.0f, juce::Font::bold)));
    g.drawText ("VOXBOX", 414, 0, 112, 42, juce::Justification::centred);

    g.setColour (juce::Colour (0xFFBFC8D2));
    g.setFont (juce::Font (juce::FontOptions (10.2f, juce::Font::bold)));
    g.drawText ("CRIMSON EDITION  |  VOCAL CHANNEL", 624, 0, 272, 42, juce::Justification::centredRight);

    // Brushed Graphite Bottom Footer Bar
    juce::ColourGradient ftrGrad (juce::Colour (0xFF23272D), 0.0f, h - 28.0f,
                                  juce::Colour (0xFF14171B), 0.0f, h, false);
    g.setGradientFill (ftrGrad);
    g.fillRect (26.0f, h - 28.0f, w - 52.0f, 28.0f);
    g.setColour (juce::Colour (0xFF8C96A1).withAlpha (0.55f));
    g.fillRect (26.0f, h - 29.0f, w - 52.0f, 1.2f);

    g.setColour (juce::Colour (0xFFC8D0D9));
    g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::bold)));
    g.drawText ("VOXBOX   |   CRIMSON SERIES   |   TAKASHI.G AUDIO",
                0, static_cast<int> (h) - 27, static_cast<int> (w), 26,
                juce::Justification::centred);

    // 6-module symmetrical grid (Left: 42..288 | Center: 302..638 | Right: 652..898)
    drawBayFrame (g, { 42.0f,  56.0f, 246.0f, 156.0f }, "TUBE PREAMP");
    drawBayFrame (g, { 568.0f, 56.0f,  70.0f, 156.0f }, "METER");
    drawBayFrame (g, { 652.0f, 56.0f, 246.0f, 156.0f }, "MASTER OUTPUT");

    drawBayFrame (g, { 42.0f,  224.0f, 246.0f, 162.0f }, "OPTO COMPRESSOR");
    drawBayFrame (g, { 302.0f, 224.0f, 336.0f, 162.0f }, "PASSIVE 3-BAND EQ");
    drawBayFrame (g, { 652.0f, 224.0f, 246.0f, 162.0f }, "DE-ESSER / LIMIT");

    // Recessed dark LCD bezels behind all readouts
    drawReadoutBezel (g, driveLbl);
    drawReadoutBezel (g, hpfLbl);
    drawReadoutBezel (g, meterModeLbl);
    drawReadoutBezel (g, outputLbl);
    drawReadoutBezel (g, compLbl);
    drawReadoutBezel (g, compARLbl);
    drawReadoutBezel (g, eqLowLbl);
    drawReadoutBezel (g, eqMidLbl);
    drawReadoutBezel (g, eqMidFreqLbl);
    drawReadoutBezel (g, eqAirLbl);
    drawReadoutBezel (g, deEssLbl);
    drawReadoutBezel (g, deEssFreqLbl);

    // Static parameter labels (platinum silver-white for crisp contrast on gunmetal)
    g.setColour (juce::Colour (0xFFD8DFE6));
    g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::bold)));

    // Preamp bay labels
    g.drawText ("DRIVE", 54, 86, 86, 14, juce::Justification::centred);
    g.drawText ("HPF", 150, 86, 62, 14, juce::Justification::centred);
    g.drawText ("PHASE", 224, 86, 52, 14, juce::Justification::centred);
    g.drawText ("180", 224, 112, 52, 13, juce::Justification::centred);
    g.drawText ("NORM", 224, 174, 52, 13, juce::Justification::centred);
    drawMiniLed (g, 250.0f, 105.0f, 3.3f, phaseToggle.getToggleState(), juce::Colour (0xFFFFB240));

    // Meter selector bay label
    g.drawText ("MODE", 572, 86, 62, 14, juce::Justification::centred);

    // Master Output bay labels
    g.drawText ("OUTPUT", 664, 86, 86, 14, juce::Justification::centred);
    g.drawText ("BYPASS", 760, 112, 58, 13, juce::Justification::centred);
    g.drawText ("ACTIVE", 760, 174, 58, 13, juce::Justification::centred);
    drawMiniLed (g, 789.0f, 105.0f, 3.3f, bypassToggle.getToggleState(), juce::Colour (0xFFFFA838));

    drawJewelLamp (g, 854.0f, 130.0f, 9.5f, ! bypassToggle.getToggleState());
    g.drawText ("POWER", 826, 152, 56, 14, juce::Justification::centred);

    // Opto Comp bay labels
    g.drawText ("COMP", 54, 254, 86, 14, juce::Justification::centred);
    g.drawText ("A / R", 150, 254, 66, 14, juce::Justification::centred);
    g.drawText ("IN", 226, 280, 48, 13, juce::Justification::centred);
    g.drawText ("OUT", 226, 344, 48, 13, juce::Justification::centred);
    drawMiniLed (g, 250.0f, 271.0f, 3.5f, compInToggle.getToggleState(), juce::Colour (0xFFFF3647));

    // Passive EQ bay labels
    g.drawText ("LOW 100", 310, 254, 66, 14, juce::Justification::centred);
    g.drawText ("MID", 386, 254, 66, 14, juce::Justification::centred);
    g.drawText ("FREQ", 460, 254, 54, 14, juce::Justification::centred);
    g.drawText ("AIR 12k", 522, 254, 66, 14, juce::Justification::centred);
    g.drawText ("IN", 594, 280, 38, 13, juce::Justification::centred);
    g.drawText ("OUT", 594, 344, 38, 13, juce::Justification::centred);
    drawMiniLed (g, 613.0f, 271.0f, 3.5f, eqInToggle.getToggleState(), juce::Colour (0xFFFF3647));

    // De-Esser bay labels
    g.drawText ("DE-ESS", 664, 254, 86, 14, juce::Justification::centred);
    g.drawText ("FREQ", 760, 254, 66, 14, juce::Justification::centred);
    g.drawText ("IN", 836, 280, 48, 13, juce::Justification::centred);
    g.drawText ("OUT", 836, 344, 48, 13, juce::Justification::centred);
    drawMiniLed (g, 860.0f, 271.0f, 3.5f, deEssInToggle.getToggleState(), juce::Colour (0xFFFF3647));
}

void VoxboxAudioProcessorEditor::resized()
{
    // Top center: VU meter (302, 56, 256, 156) + METER bay (568, 56, 70, 156)
    vuMeter.setBounds (302, 56, 256, 156);
    meterModeSlider.setBounds (575, 111, 56, 56);
    meterModeLbl.setBounds (575, 182, 56, 18);

    // Top left: Tube Preamp bay (42, 56, 246, 156)
    driveSlider.setBounds (56, 100, 82, 82);
    driveLbl.setBounds (64, 182, 66, 18);

    hpfSlider.setBounds (153, 111, 56, 56);
    hpfLbl.setBounds (151, 182, 60, 18);

    phaseToggle.setBounds (230, 126, 40, 46);

    // Top right: Master Output bay (652, 56, 246, 156)
    outputSlider.setBounds (666, 100, 82, 82);
    outputLbl.setBounds (674, 182, 66, 18);

    bypassToggle.setBounds (769, 126, 40, 46);

    // Bottom left: Opto Comp bay (42, 224, 246, 162)
    compSlider.setBounds (56, 268, 82, 82);
    compLbl.setBounds (64, 355, 66, 18);

    compARSlider.setBounds (153, 279, 60, 60);
    compARLbl.setBounds (148, 355, 70, 18);

    compInToggle.setBounds (230, 294, 40, 46);

    // Bottom center: Passive 3-Band EQ bay (302, 224, 336, 162)
    eqLowSlider.setBounds (310, 276, 66, 66);
    eqLowLbl.setBounds (310, 355, 66, 18);

    eqMidSlider.setBounds (386, 276, 66, 66);
    eqMidLbl.setBounds (386, 355, 66, 18);

    eqMidFreqSlider.setBounds (462, 284, 50, 50);
    eqMidFreqLbl.setBounds (456, 355, 62, 18);

    eqAirSlider.setBounds (522, 276, 66, 66);
    eqAirLbl.setBounds (522, 355, 66, 18);

    eqInToggle.setBounds (596, 294, 34, 46);

    // Bottom right: De-Esser / Limit bay (652, 224, 246, 162)
    deEssSlider.setBounds (666, 268, 82, 82);
    deEssLbl.setBounds (674, 355, 66, 18);

    deEssFreqSlider.setBounds (762, 278, 62, 62);
    deEssFreqLbl.setBounds (760, 355, 66, 18);

    deEssInToggle.setBounds (840, 294, 40, 46);
}
