#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <algorithm>
#include <memory>
#include <vector>

// ==============================================================================
// StereoBiquad RBJ Audio EQ Cookbook implementations
// ==============================================================================
void StereoBiquad::setHighPass (double sampleRate, double fc, double q) noexcept
{
    const double safeFc = juce::jlimit (10.0, sampleRate * 0.45, fc);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * safeFc / sampleRate;
    const double cw = std::cos (w0);
    const double sw = std::sin (w0);
    const double alpha = sw / (2.0 * std::max (0.1, q));

    setCoeffs ((1.0 + cw) * 0.5, -(1.0 + cw), (1.0 + cw) * 0.5,
               1.0 + alpha, -2.0 * cw, 1.0 - alpha);
}

void StereoBiquad::setLowShelf (double sampleRate, double fc, double gainDb, double slope) noexcept
{
    const double safeFc = juce::jlimit (20.0, sampleRate * 0.45, fc);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * safeFc / sampleRate;
    const double cw = std::cos (w0);
    const double sw = std::sin (w0);
    const double alpha = sw * 0.5 * std::sqrt (std::max (0.01, (A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0));
    const double sqA = 2.0 * std::sqrt (A) * alpha;

    setCoeffs (A * ((A + 1.0) - (A - 1.0) * cw + sqA),
               2.0 * A * ((A - 1.0) - (A + 1.0) * cw),
               A * ((A + 1.0) - (A - 1.0) * cw - sqA),
               (A + 1.0) + (A - 1.0) * cw + sqA,
               -2.0 * ((A - 1.0) + (A + 1.0) * cw),
               (A + 1.0) + (A - 1.0) * cw - sqA);
}

void StereoBiquad::setHighShelf (double sampleRate, double fc, double gainDb, double slope) noexcept
{
    const double safeFc = juce::jlimit (100.0, sampleRate * 0.45, fc);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * safeFc / sampleRate;
    const double cw = std::cos (w0);
    const double sw = std::sin (w0);
    const double alpha = sw * 0.5 * std::sqrt (std::max (0.01, (A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0));
    const double sqA = 2.0 * std::sqrt (A) * alpha;

    setCoeffs (A * ((A + 1.0) + (A - 1.0) * cw + sqA),
               -2.0 * A * ((A - 1.0) + (A + 1.0) * cw),
               A * ((A + 1.0) + (A - 1.0) * cw - sqA),
               (A + 1.0) - (A - 1.0) * cw + sqA,
               2.0 * ((A - 1.0) - (A + 1.0) * cw),
               (A + 1.0) - (A - 1.0) * cw - sqA);
}

void StereoBiquad::setPeaking (double sampleRate, double fc, double gainDb, double q) noexcept
{
    const double safeFc = juce::jlimit (40.0, sampleRate * 0.45, fc);
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * safeFc / sampleRate;
    const double cw = std::cos (w0);
    const double sw = std::sin (w0);
    const double alpha = sw / (2.0 * std::max (0.1, q));

    setCoeffs (1.0 + alpha * A, -2.0 * cw, 1.0 - alpha * A,
               1.0 + alpha / A, -2.0 * cw, 1.0 - alpha / A);
}

void StereoBiquad::setBandPass0dB (double sampleRate, double fc, double q) noexcept
{
    const double safeFc = juce::jlimit (500.0, sampleRate * 0.45, fc);
    const double w0 = 2.0 * juce::MathConstants<double>::pi * safeFc / sampleRate;
    const double cw = std::cos (w0);
    const double sw = std::sin (w0);
    const double alpha = sw / (2.0 * std::max (0.2, q));

    setCoeffs (alpha, 0.0, -alpha,
               1.0 + alpha, -2.0 * cw, 1.0 - alpha);
}

// ==============================================================================
// VoxboxAudioProcessor
// ==============================================================================
VoxboxAudioProcessor::VoxboxAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    driveParam      = apvts.getRawParameterValue (kDriveId);
    hpfModeParam    = apvts.getRawParameterValue (kHpfModeId);
    phaseInvParam   = apvts.getRawParameterValue (kPhaseInvId);

    compAmountParam = apvts.getRawParameterValue (kCompAmountId);
    compARModeParam = apvts.getRawParameterValue (kCompARModeId);
    compInParam     = apvts.getRawParameterValue (kCompInId);

    eqLowParam      = apvts.getRawParameterValue (kEqLowId);
    eqMidParam      = apvts.getRawParameterValue (kEqMidId);
    eqMidFreqParam  = apvts.getRawParameterValue (kEqMidFreqId);
    eqAirParam      = apvts.getRawParameterValue (kEqAirId);
    eqInParam       = apvts.getRawParameterValue (kEqInId);

    deEssAmtParam   = apvts.getRawParameterValue (kDeEssAmtId);
    deEssFreqParam  = apvts.getRawParameterValue (kDeEssFreqId);
    deEssInParam    = apvts.getRawParameterValue (kDeEssInId);

    outputGainParam = apvts.getRawParameterValue (kOutputGainId);
    bypassParam     = apvts.getRawParameterValue (kBypassId);
}

VoxboxAudioProcessor::~VoxboxAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout VoxboxAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Preamp
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kDriveId, 1 }, "Input Drive",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kHpfModeId, 1 }, "HPF",
        juce::StringArray { "OFF", "80 Hz", "120 Hz" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kPhaseInvId, 1 }, "Polarity Invert", false));

    // Optical Compressor
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kCompAmountId, 1 }, "Comp Amount",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kCompARModeId, 1 }, "Comp A/R",
        juce::StringArray { "1 Fast", "2 Med-F", "3 Med", "4 Smooth", "5 Slow" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kCompInId, 1 }, "Comp In", true));

    // Passive 3-Band EQ
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kEqLowId, 1 }, "EQ Low 100Hz",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kEqMidId, 1 }, "EQ Mid",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kEqMidFreqId, 1 }, "EQ Mid Freq",
        juce::StringArray { "1.5 kHz", "3.0 kHz", "5.0 kHz" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kEqAirId, 1 }, "EQ Air 12kHz",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kEqInId, 1 }, "EQ In", true));

    // De-Esser / Dynamic Sibilance Control
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kDeEssAmtId, 1 }, "De-Ess",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kDeEssFreqId, 1 }, "De-Ess Freq",
        juce::NormalisableRange<float> (4000.0f, 10000.0f, 10.0f, 0.85f), 6500.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kDeEssInId, 1 }, "De-Ess In", true));

    // Output & Metering
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kOutputGainId, 1 }, "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kMeterModeId, 1 }, "Meter Mode",
        juce::StringArray { "GR", "DE-ESS", "OUT" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kBypassId, 1 }, "Bypass", false));

    return { params.begin(), params.end() };
}

const juce::String VoxboxAudioProcessor::getName() const { return JucePlugin_Name; }
bool VoxboxAudioProcessor::acceptsMidi() const { return false; }
bool VoxboxAudioProcessor::producesMidi() const { return false; }
bool VoxboxAudioProcessor::isMidiEffect() const { return false; }
double VoxboxAudioProcessor::getTailLengthSeconds() const { return 1.2; }

int VoxboxAudioProcessor::getNumPrograms() { return 1; }
int VoxboxAudioProcessor::getCurrentProgram() { return 0; }
void VoxboxAudioProcessor::setCurrentProgram (int) {}
const juce::String VoxboxAudioProcessor::getProgramName (int) { return {}; }
void VoxboxAudioProcessor::changeProgramName (int, const juce::String&) {}

void VoxboxAudioProcessor::updateFilterCoefficients (int hpfMode, float lowDb, float midDb,
                                                     int midFreqIdx, float airDb,
                                                     float deEssFreqHz, bool forceUpdate)
{
    if (forceUpdate || hpfMode != lastHpfMode)
    {
        const double fc = (hpfMode == 1) ? 80.0 : ((hpfMode == 2) ? 120.0 : 20.0);
        hpfFilter.setHighPass (currentSampleRate, fc, 0.70710678);
        lastHpfMode = hpfMode;
    }

    if (forceUpdate || std::abs (lowDb - lastLowDb) > 0.01f)
    {
        eqLowFilter.setLowShelf (currentSampleRate, 100.0, static_cast<double> (lowDb), 0.85);
        lastLowDb = lowDb;
    }

    if (forceUpdate || std::abs (midDb - lastMidDb) > 0.01f || midFreqIdx != lastMidFreqIdx)
    {
        const double midFc = (midFreqIdx == 0) ? 1500.0 : ((midFreqIdx == 2) ? 5000.0 : 3000.0);
        eqMidFilter.setPeaking (currentSampleRate, midFc, static_cast<double> (midDb), 0.80);
        lastMidDb = midDb;
        lastMidFreqIdx = midFreqIdx;
    }

    if (forceUpdate || std::abs (airDb - lastAirDb) > 0.01f)
    {
        eqAirFilter.setHighShelf (currentSampleRate, 12000.0, static_cast<double> (airDb), 0.85);
        lastAirDb = airDb;
    }

    if (forceUpdate || std::abs (deEssFreqHz - lastDeEssFreq) > 5.0f)
    {
        deEssBpf.setBandPass0dB (currentSampleRate, static_cast<double> (deEssFreqHz), 1.60);
        lastDeEssFreq = deEssFreqHz;
    }
}

void VoxboxAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = (sampleRate > 0.0) ? sampleRate : 48000.0;
    const float sr = static_cast<float> (currentSampleRate);

    auto coeffFromSec = [sr] (float sec) -> float
    {
        return std::exp (-1.0f / std::max (1.0f, sec * sr));
    };

    // DC blocker (~15 Hz) after asymmetric tube saturation
    dcCoeff = std::exp (-2.0f * juce::MathConstants<float>::pi * 15.0f / sr);
    dcPrevInL = dcPrevOutL = dcPrevInR = dcPrevOutR = 0.0f;

    // Optical sidechain HPF (~100 Hz)
    scHpCoeff = std::exp (-2.0f * juce::MathConstants<float>::pi * 100.0f / sr);
    scHpPrevIn = scHpPrevOut = 0.0f;

    // 5 ELOP-inspired Attack/Release profiles (dual-stage optical ballistics)
    const float attFastSec[5] = { 0.004f, 0.007f, 0.010f, 0.018f, 0.030f };
    const float attSlowSec[5] = { 0.014f, 0.022f, 0.032f, 0.050f, 0.075f };
    const float relFastSec[5] = { 0.045f, 0.065f, 0.085f, 0.130f, 0.220f };
    const float relSlowSec[5] = { 0.350f, 0.600f, 0.900f, 1.400f, 2.200f };

    for (int i = 0; i < 5; ++i)
    {
        compAttFast[i] = coeffFromSec (attFastSec[i]);
        compAttSlow[i] = coeffFromSec (attSlowSec[i]);
        compRelFast[i] = coeffFromSec (relFastSec[i]);
        compRelSlow[i] = coeffFromSec (relSlowSec[i]);
    }

    grFastDb = 0.0f;
    grSlowDb = 0.0f;

    // De-esser detector ballistics (fast catch, clean recovery)
    deEssAttCoeff = coeffFromSec (0.0015f);
    deEssRelCoeff = coeffFromSec (0.035f);
    deEssEnv = 0.0f;
    deEssGrDbState = 0.0f;

    // Classic VU meter integration (~250 ms)
    vuRmsCoeff = coeffFromSec (0.250f);
    vuRmsSq = 0.0f;

    hpfFilter.reset();
    eqLowFilter.reset();
    eqMidFilter.reset();
    eqAirFilter.reset();
    deEssBpf.reset();

    updateFilterCoefficients (
        static_cast<int> (hpfModeParam != nullptr ? hpfModeParam->load() : 0),
        eqLowParam != nullptr ? eqLowParam->load() : 0.0f,
        eqMidParam != nullptr ? eqMidParam->load() : 0.0f,
        static_cast<int> (eqMidFreqParam != nullptr ? eqMidFreqParam->load() : 1),
        eqAirParam != nullptr ? eqAirParam->load() : 0.0f,
        deEssFreqParam != nullptr ? deEssFreqParam->load() : 6500.0f,
        true);

    smoothedDriveDb.reset (currentSampleRate, 0.020);
    smoothedDriveDb.setCurrentAndTargetValue (driveParam != nullptr ? driveParam->load() : 0.0f);

    smoothedCompAmt.reset (currentSampleRate, 0.020);
    smoothedCompAmt.setCurrentAndTargetValue (compAmountParam != nullptr ? compAmountParam->load() : 0.0f);

    smoothedDeEssAmt.reset (currentSampleRate, 0.020);
    smoothedDeEssAmt.setCurrentAndTargetValue (deEssAmtParam != nullptr ? deEssAmtParam->load() : 0.0f);

    smoothedOutDb.reset (currentSampleRate, 0.020);
    smoothedOutDb.setCurrentAndTargetValue (outputGainParam != nullptr ? outputGainParam->load() : 0.0f);

    const float initActive = (bypassParam != nullptr && bypassParam->load() >= 0.5f) ? 0.0f : 1.0f;
    smoothedActive.reset (currentSampleRate, 0.015);
    smoothedActive.setCurrentAndTargetValue (initActive);

    currentCompGrDb.store (0.0f, std::memory_order_relaxed);
    currentDeEssGrDb.store (0.0f, std::memory_order_relaxed);
    currentOutputVuDb.store (-20.0f, std::memory_order_relaxed);
}

void VoxboxAudioProcessor::releaseResources() {}

bool VoxboxAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    return (outSet == layouts.getMainInputChannelSet());
}

void VoxboxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples == 0 || totalIn == 0)
        return;

    // Fetch current parameters
    const float targetDriveDb = (driveParam != nullptr) ? driveParam->load() : 0.0f;
    const int   hpfMode       = (hpfModeParam != nullptr) ? juce::jlimit (0, 2, static_cast<int> (hpfModeParam->load())) : 0;
    const bool  phaseInv      = (phaseInvParam != nullptr) && (phaseInvParam->load() >= 0.5f);

    const float targetCompAmt = (compAmountParam != nullptr) ? compAmountParam->load() : 0.0f;
    const int   arMode        = (compARModeParam != nullptr) ? juce::jlimit (0, 4, static_cast<int> (compARModeParam->load())) : 2;
    const bool  compIn        = (compInParam == nullptr) || (compInParam->load() >= 0.5f);

    const float eqLowDb       = (eqLowParam != nullptr) ? eqLowParam->load() : 0.0f;
    const float eqMidDb       = (eqMidParam != nullptr) ? eqMidParam->load() : 0.0f;
    const int   eqMidFreqIdx  = (eqMidFreqParam != nullptr) ? juce::jlimit (0, 2, static_cast<int> (eqMidFreqParam->load())) : 1;
    const float eqAirDb       = (eqAirParam != nullptr) ? eqAirParam->load() : 0.0f;
    const bool  eqIn          = (eqInParam == nullptr) || (eqInParam->load() >= 0.5f);

    const float targetDeEss   = (deEssAmtParam != nullptr) ? deEssAmtParam->load() : 0.0f;
    const float deEssFreqHz   = (deEssFreqParam != nullptr) ? deEssFreqParam->load() : 6500.0f;
    const bool  deEssIn       = (deEssInParam == nullptr) || (deEssInParam->load() >= 0.5f);

    const float targetOutDb   = (outputGainParam != nullptr) ? outputGainParam->load() : 0.0f;
    const bool  isBypassed    = (bypassParam != nullptr) && (bypassParam->load() >= 0.5f);

    updateFilterCoefficients (hpfMode, eqLowDb, eqMidDb, eqMidFreqIdx, eqAirDb, deEssFreqHz, false);

    smoothedDriveDb.setTargetValue (targetDriveDb);
    smoothedCompAmt.setTargetValue (compIn ? targetCompAmt : 0.0f);
    smoothedDeEssAmt.setTargetValue (deEssIn ? targetDeEss : 0.0f);
    smoothedOutDb.setTargetValue (targetOutDb);
    smoothedActive.setTargetValue (isBypassed ? 0.0f : 1.0f);

    // Subtle asymmetric tube warmth constants (exact unity slope at 0 dB)
    constexpr float tubeDrive = 0.72f;
    constexpr float tubeAsym  = 0.08f;
    const float tubeOffset    = std::tanh (tubeAsym);
    const float tubeNormSlope = (1.0f - tubeOffset * tubeOffset) * tubeDrive;
    const float polMult       = phaseInv ? -1.0f : 1.0f;

    const float attF = compAttFast[arMode];
    const float attS = compAttSlow[arMode];
    const float relF = compRelFast[arMode];
    const float relS = compRelSlow[arMode];

    float* leftPtr  = buffer.getWritePointer (0);
    float* rightPtr = (totalIn > 1) ? buffer.getWritePointer (1) : nullptr;

    float blockMaxCompGr  = 0.0f;
    float blockMaxDeEssGr = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float dryL = leftPtr[n];
        const float dryR = (rightPtr != nullptr) ? rightPtr[n] : dryL;

        const float driveDb   = smoothedDriveDb.getNextValue();
        const float compAmt   = smoothedCompAmt.getNextValue();
        const float deEssAmt  = smoothedDeEssAmt.getNextValue();
        const float outDb     = smoothedOutDb.getNextValue();
        const float activeMix = smoothedActive.getNextValue();

        float sL = dryL * polMult;
        float sR = dryR * polMult;

        // 1. Preamp High-Pass Filter (OFF / 80 / 120 Hz)
        if (hpfMode > 0)
        {
            sL = hpfFilter.processL (sL);
            sR = hpfFilter.processR (sR);
        }

        // 2. Tube Preamp Drive + subtle even/odd warmth + DC blocker
        const float preGain = std::pow (10.0f, driveDb * 0.05f);
        const float satL = (std::tanh ((sL * preGain) * tubeDrive + tubeAsym) - tubeOffset) / tubeNormSlope;
        const float satR = (std::tanh ((sR * preGain) * tubeDrive + tubeAsym) - tubeOffset) / tubeNormSlope;

        float dcL = dcCoeff * (dcPrevOutL + satL - dcPrevInL);
        dcPrevInL = satL;
        dcPrevOutL = std::isfinite (dcL) ? dcL : 0.0f;

        float dcR = dcCoeff * (dcPrevOutR + satR - dcPrevInR);
        dcPrevInR = satR;
        dcPrevOutR = std::isfinite (dcR) ? dcR : 0.0f;

        // Keep preamp makeup transparent unless driven hard
        sL = dcPrevOutL;
        sR = dcPrevOutR;

        // 3. Stereo-linked Optical Compressor (ELOP-inspired dual-stage T4B)
        const float scIn = (rightPtr != nullptr) ? 0.5f * (sL + sR) : sL;
        const float scHp = scHpCoeff * (scHpPrevOut + scIn - scHpPrevIn);
        scHpPrevIn = scIn;
        scHpPrevOut = std::isfinite (scHp) ? scHp : 0.0f;

        const float envDb = 20.0f * std::log10 (std::max (std::abs (scHpPrevOut), 1.0e-5f));
        float targetGrDb = 0.0f;

        if (compAmt > 0.05f)
        {
            const float thresholdDb = -(compAmt / 100.0f) * 44.0f;
            const float over = envDb - thresholdDb;
            constexpr float slope = 0.68f;  // ~3.1:1 smooth optical vocal curve
            constexpr float knee  = 10.0f;

            if (over >= knee * 0.5f)
                targetGrDb = over * slope;
            else if (over > -knee * 0.5f)
            {
                const float x = over + knee * 0.5f;
                targetGrDb = slope * (x * x) / (2.0f * knee);
            }
        }

        targetGrDb = juce::jlimit (0.0f, 30.0f, targetGrDb);

        grFastDb = (targetGrDb > grFastDb)
                       ? (attF * grFastDb + (1.0f - attF) * targetGrDb)
                       : (relF * grFastDb + (1.0f - relF) * targetGrDb);
        grSlowDb = (targetGrDb > grSlowDb)
                       ? (attS * grSlowDb + (1.0f - attS) * targetGrDb)
                       : (relS * grSlowDb + (1.0f - relS) * targetGrDb);

        const float compGrDb = 0.55f * grFastDb + 0.45f * grSlowDb;
        if (compGrDb > blockMaxCompGr)
            blockMaxCompGr = compGrDb;

        const float compGain = std::pow (10.0f, -compGrDb * 0.05f);
        sL *= compGain;
        sR *= compGain;

        // 4. Passive 3-Band Musical EQ (100 Hz Low / 1.5-3-5 kHz Mid / 12 kHz Air)
        if (eqIn)
        {
            if (std::abs (eqLowDb) > 0.05f)
            {
                sL = eqLowFilter.processL (sL);
                sR = eqLowFilter.processR (sR);
            }
            if (std::abs (eqMidDb) > 0.05f)
            {
                sL = eqMidFilter.processL (sL);
                sR = eqMidFilter.processR (sR);
            }
            if (std::abs (eqAirDb) > 0.05f)
            {
                sL = eqAirFilter.processL (sL);
                sR = eqAirFilter.processR (sR);
            }
        }

        // 5. Dynamic Bell De-Esser (exact 0 dB flat reconstruction at rest)
        const float bpL = deEssBpf.processL (sL);
        const float bpR = deEssBpf.processR (sR);
        const float sibPeak = (rightPtr != nullptr) ? std::max (std::abs (bpL), std::abs (bpR)) : std::abs (bpL);

        const float dCoeff = (sibPeak > deEssEnv) ? deEssAttCoeff : deEssRelCoeff;
        deEssEnv = dCoeff * deEssEnv + (1.0f - dCoeff) * sibPeak;

        float targetDeEssGr = 0.0f;
        if (deEssAmt > 0.05f)
        {
            const float sibDb = 20.0f * std::log10 (std::max (deEssEnv, 1.0e-5f));
            const float sibThr = -4.0f - (deEssAmt / 100.0f) * 34.0f;
            if (sibDb > sibThr)
                targetDeEssGr = juce::jlimit (0.0f, 14.0f, (sibDb - sibThr) * 0.80f);
        }

        deEssGrDbState = 0.85f * deEssGrDbState + 0.15f * targetDeEssGr;
        if (deEssGrDbState > blockMaxDeEssGr)
            blockMaxDeEssGr = deEssGrDbState;

        if (deEssAmt > 0.05f && deEssGrDbState > 0.01f)
        {
            const float sibGain = std::pow (10.0f, -deEssGrDbState * 0.05f);
            const float cutAmt = 1.0f - sibGain;
            sL -= cutAmt * bpL;
            sR -= cutAmt * bpR;
        }

        // 6. Output Gain + gentle transformer-style soft ceiling
        const float outGain = std::pow (10.0f, outDb * 0.05f);
        float wetL = std::tanh ((sL * outGain) * 0.45f) / 0.45f;
        float wetR = std::tanh ((sR * outGain) * 0.45f) / 0.45f;

        float outL = dryL + (wetL - dryL) * activeMix;
        float outR = dryR + (wetR - dryR) * activeMix;

        if (! std::isfinite (outL)) outL = 0.0f;
        if (! std::isfinite (outR)) outR = 0.0f;
        outL = juce::jlimit (-4.0f, 4.0f, outL);
        outR = juce::jlimit (-4.0f, 4.0f, outR);

        leftPtr[n] = outL;
        if (rightPtr != nullptr)
            rightPtr[n] = outR;

        const float monoSq = (rightPtr != nullptr) ? 0.5f * (outL * outL + outR * outR) : (outL * outL);
        vuRmsSq = vuRmsCoeff * vuRmsSq + (1.0f - vuRmsCoeff) * monoSq;
    }

    // Calibrated so -18 dBFS RMS ~= 0 VU
    const float rmsDb = 20.0f * std::log10 (std::max (std::sqrt (vuRmsSq), 1.0e-5f));
    const float vuDb  = juce::jlimit (-20.0f, 3.0f, rmsDb + 18.0f);

    currentCompGrDb.store (isBypassed ? 0.0f : blockMaxCompGr, std::memory_order_relaxed);
    currentDeEssGrDb.store (isBypassed ? 0.0f : blockMaxDeEssGr, std::memory_order_relaxed);
    currentOutputVuDb.store (vuDb, std::memory_order_relaxed);
}

bool VoxboxAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* VoxboxAudioProcessor::createEditor()
{
    return new VoxboxAudioProcessorEditor (*this);
}

void VoxboxAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VoxboxAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxboxAudioProcessor();
}
