#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "ParameterIDs.hpp"
#include "apc/juce/ApcWebBridge.h"

namespace apc::web { class ApvtsParams; }

//==============================================================================
/**
    ChameleonProcessor — clean equalizer and stereo processor.
    Parallel Vitalizer topology without the tube drive stage.
*/
class ChameleonProcessorAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    ChameleonProcessorAudioProcessor();
    ~ChameleonProcessorAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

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
    // Parameter access (used by editor relays and DSP)
    juce::AudioProcessorValueTreeState apvts;

    // APC UI kit backend (preset store + params + bridge state; filled in the
    // constructor, read by the editor's ApcBridge - see ui-kit-native.md)
    apc::web::ApcBackend apcBackend;

    // Meter peaks (linear, written by processBlock, read+cleared by the editor timer)
    juce::Atomic<float> inputPeakLevel { 0.0f };
    juce::Atomic<float> outputPeakLevel { 0.0f };

private:
    //==============================================================================
    // APC UI kit (preset store behind apcBackend; processor-owned, editor borrows)
    apc::web::ParamTable paramTable;
    std::unique_ptr<apc::web::ApvtsParams> apcParams;
    std::unique_ptr<apc::presets::Store> presets;

    //==============================================================================
    // DSP Components
    // Biquad filters (one per channel per filter)
    juce::dsp::IIR::Filter<float> bassSoftLowpassL, bassSoftLowpassR;
    juce::dsp::IIR::Filter<float> bassTightLowpassL, bassTightLowpassR;
    juce::dsp::IIR::Filter<float> midHiHighpassL, midHiHighpassR;
    juce::dsp::IIR::Filter<float> midHiAllpassL, midHiAllpassR;
    juce::dsp::IIR::Filter<float> lcEqHighShelfL, lcEqHighShelfR;
    juce::dsp::IIR::Filter<float> lcEqDipL, lcEqDipR;
    juce::dsp::IIR::Filter<float> stereoSideHighpassL;
    juce::dsp::IIR::Filter<float> stereoSideAllpassL;

    // Bass compressor (feed-forward, threshold from parameter)
    juce::dsp::Compressor<float> bassCompressor;

    // Parallel-path scratch buffers (sized in prepareToPlay; no RT allocation)
    juce::AudioBuffer<float> bassBuffer, midHiBuffer;

    // Analog warmth: 2x oversampled gentle tanh saturation (parallel blend)
    juce::dsp::Oversampling<float> warmthOversampler { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR };

    // Sample rate
    double currentSampleRate = 44100.0;

    // Parameter smoothing (anti-zipper)
    juce::SmoothedValue<float> smoothedBassGain;
    juce::SmoothedValue<float> smoothedBassSound;
    juce::SmoothedValue<float> smoothedBassCompThresh;
    juce::SmoothedValue<float> smoothedMidHiTune;
    juce::SmoothedValue<float> smoothedProcessMix;
    juce::SmoothedValue<float> smoothedLcEqFreq;
    juce::SmoothedValue<float> smoothedLcEqIntensity;
    juce::SmoothedValue<float> smoothedStereoWidth;
    juce::SmoothedValue<float> smoothedWarmth;

    // Coefficient cache: tuned filters are only redesigned when a smoothed
    // parameter actually moves (no per-block allocations in steady state)
    float lastMidHiTune = -1.0f, lastLcEqFreq = -1.0f, lastLcEqIntensity = -1.0f;
    void updateTunedCoefficients (float midHiTune, float lcEqFreq, float lcEqIntensity);

    // Atomic bypass flag
    juce::Atomic<bool> bypassFlag { false };

    //==============================================================================
    // Parameter layout
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    //==============================================================================
    // Helper: create RBJ biquad coefficients
    static juce::dsp::IIR::Coefficients<float>::Ptr makeLowpass (double sampleRate, double freq, double q);
    static juce::dsp::IIR::Coefficients<float>::Ptr makeHighpass (double sampleRate, double freq, double q);
    static juce::dsp::IIR::Coefficients<float>::Ptr makeAllpass (double sampleRate, double freq, double q);
    static juce::dsp::IIR::Coefficients<float>::Ptr makeHighShelf (double sampleRate, double freq, double q, double gainDb);
    static juce::dsp::IIR::Coefficients<float>::Ptr makePeaking (double sampleRate, double freq, double q, double gainDb);

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChameleonProcessorAudioProcessor)
};
