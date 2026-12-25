#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

// Lightweight stereo RBJ biquad filter (Direct Form II Transposed)
struct StereoBiquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1L = 0.0, z2L = 0.0;
    double z1R = 0.0, z2R = 0.0;

    void reset() noexcept
    {
        z1L = z2L = z1R = z2R = 0.0;
    }

    void setCoeffs (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    {
        const double inv = (std::abs (na0) > 1.0e-12) ? (1.0 / na0) : 1.0;
        b0 = nb0 * inv;
        b1 = nb1 * inv;
        b2 = nb2 * inv;
        a1 = na1 * inv;
        a2 = na2 * inv;
    }

    inline float processL (float x) noexcept
    {
        const double in = static_cast<double> (x);
        const double out = b0 * in + z1L;
        z1L = b1 * in - a1 * out + z2L;
        z2L = b2 * in - a2 * out;
        return static_cast<float> (out);
    }

    inline float processR (float x) noexcept
    {
        const double in = static_cast<double> (x);
        const double out = b0 * in + z1R;
        z1R = b1 * in - a1 * out + z2R;
        z2R = b2 * in - a2 * out;
        return static_cast<float> (out);
    }

    void setHighPass (double sampleRate, double fc, double q = 0.70710678) noexcept;
    void setLowShelf (double sampleRate, double fc, double gainDb, double slope = 0.85) noexcept;
    void setHighShelf (double sampleRate, double fc, double gainDb, double slope = 0.85) noexcept;
    void setPeaking (double sampleRate, double fc, double gainDb, double q = 0.80) noexcept;
    void setBandPass0dB (double sampleRate, double fc, double q = 1.60) noexcept;
};

class VoxboxAudioProcessor : public juce::AudioProcessor
{
public:
    VoxboxAudioProcessor();
    ~VoxboxAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    float getCompGrDb() const noexcept   { return currentCompGrDb.load (std::memory_order_relaxed); }
    float getDeEssGrDb() const noexcept  { return currentDeEssGrDb.load (std::memory_order_relaxed); }
    float getOutputVuDb() const noexcept { return currentOutputVuDb.load (std::memory_order_relaxed); }

    // Parameter IDs
    static constexpr const char* kDriveId      = "drive";
    static constexpr const char* kHpfModeId    = "hpfMode";
    static constexpr const char* kPhaseInvId   = "phaseInv";

    static constexpr const char* kCompAmountId = "compAmount";
    static constexpr const char* kCompARModeId = "compARMode";
    static constexpr const char* kCompInId     = "compIn";

    static constexpr const char* kEqLowId      = "eqLow";
    static constexpr const char* kEqMidId      = "eqMid";
    static constexpr const char* kEqMidFreqId  = "eqMidFreq";
    static constexpr const char* kEqAirId      = "eqAir";
    static constexpr const char* kEqInId       = "eqIn";

    static constexpr const char* kDeEssAmtId   = "deEssAmt";
    static constexpr const char* kDeEssFreqId  = "deEssFreq";
    static constexpr const char* kDeEssInId    = "deEssIn";

    static constexpr const char* kOutputGainId = "outputGain";
    static constexpr const char* kMeterModeId  = "meterMode";
    static constexpr const char* kBypassId     = "bypass";

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFilterCoefficients (int hpfMode, float lowDb, float midDb, int midFreqIdx,
                                   float airDb, float deEssFreqHz, bool forceUpdate);

    // Raw APVTS pointers
    std::atomic<float>* driveParam      = nullptr;
    std::atomic<float>* hpfModeParam    = nullptr;
    std::atomic<float>* phaseInvParam   = nullptr;

    std::atomic<float>* compAmountParam = nullptr;
    std::atomic<float>* compARModeParam = nullptr;
    std::atomic<float>* compInParam     = nullptr;

    std::atomic<float>* eqLowParam      = nullptr;
    std::atomic<float>* eqMidParam      = nullptr;
    std::atomic<float>* eqMidFreqParam  = nullptr;
    std::atomic<float>* eqAirParam      = nullptr;
    std::atomic<float>* eqInParam       = nullptr;

    std::atomic<float>* deEssAmtParam   = nullptr;
    std::atomic<float>* deEssFreqParam  = nullptr;
    std::atomic<float>* deEssInParam    = nullptr;

    std::atomic<float>* outputGainParam = nullptr;
    std::atomic<float>* bypassParam     = nullptr;

    // Metering atomics (audio -> UI)
    std::atomic<float> currentCompGrDb   { 0.0f };
    std::atomic<float> currentDeEssGrDb  { 0.0f };
    std::atomic<float> currentOutputVuDb { -20.0f };

    double currentSampleRate = 48000.0;

    // Preamp HPF & DC blocker
    StereoBiquad hpfFilter;
    float dcCoeff = 0.995f;
    float dcPrevInL = 0.0f, dcPrevOutL = 0.0f;
    float dcPrevInR = 0.0f, dcPrevOutR = 0.0f;

    // Optical compressor state (stereo-linked, 100 Hz SC HPF, 5 A/R presets)
    float scHpCoeff = 0.98f;
    float scHpPrevIn = 0.0f, scHpPrevOut = 0.0f;
    float grFastDb = 0.0f;
    float grSlowDb = 0.0f;

    float compAttFast[5] = {};
    float compAttSlow[5] = {};
    float compRelFast[5] = {};
    float compRelSlow[5] = {};

    // Passive 3-band EQ
    StereoBiquad eqLowFilter;
    StereoBiquad eqMidFilter;
    StereoBiquad eqAirFilter;

    // Dynamic bell De-Esser
    StereoBiquad deEssBpf;
    float deEssAttCoeff = 0.0f;
    float deEssRelCoeff = 0.0f;
    float deEssEnv = 0.0f;
    float deEssGrDbState = 0.0f;

    // Output VU RMS tracker
    float vuRmsCoeff = 0.999f;
    float vuRmsSq = 0.0f;

    // Cached params for coefficient updates
    int   lastHpfMode    = -1;
    float lastLowDb      = -999.0f;
    float lastMidDb      = -999.0f;
    int   lastMidFreqIdx = -1;
    float lastAirDb      = -999.0f;
    float lastDeEssFreq  = -999.0f;

    // Smoothers
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDriveDb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedCompAmt;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDeEssAmt;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedOutDb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedActive;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxboxAudioProcessor)
};
