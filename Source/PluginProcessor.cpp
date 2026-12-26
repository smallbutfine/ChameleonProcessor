#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "apc/juce/ApcApvtsParams.h"

//==============================================================================
ChameleonProcessorAudioProcessor::ChameleonProcessorAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : juce::AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
#endif
                          ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
    // Parameter help table — the ONE place help text lives (ui-kit-native.md §3)
    static const char* const paramTableJson = R"JSON({
  "chmp_bass_gain":       { "name": "Bass Gain", "unit": "", "group": "Bass",
    "help": { "what": "Level of the parallel bass path added to the dry signal.", "effect": "Higher adds low-end weight and sub presence.", "how": "Drag, or use arrow keys on the focused knob." } },
  "chmp_bass_sound":      { "name": "Bass Sound", "unit": "", "group": "Bass",
    "help": { "what": "Morphs the bass character between the Soft and Tight lowpass shapes.", "effect": "Left is warm and round, right is punchy and controlled.", "how": "Drag between Soft and Tight." } },
  "chmp_bass_comp_thresh":{ "name": "Bass Comp Thresh", "unit": "dB", "group": "Bass",
    "help": { "what": "Threshold of the feed-forward compressor on the bass path.", "effect": "Lower threshold compresses the lows more and keeps them steady.", "how": "Drag; typical starting points are -20 to -12 dB." } },
  "chmp_mid_hi_tune":     { "name": "Mid-Hi Tune", "unit": "Hz", "group": "Mid-Hi",
    "help": { "what": "Center frequency of the demasking highpass/allpass network.", "effect": "Higher focuses the effect on presence and air; lower reaches into the mids.", "how": "Drag; start around 3.5 kHz for vocals." } },
  "chmp_process_mix":     { "name": "Process Mix", "unit": "", "group": "Mid-Hi",
    "help": { "what": "Amount of the processed mid-high path added in parallel.", "effect": "Higher unmasks and separates mid-high content from its neighbours.", "how": "Drag; 0.3-0.6 is a musical range." } },
  "chmp_lc_eq_freq":      { "name": "LC-EQ Freq", "unit": "Hz", "group": "LC-EQ",
    "help": { "what": "Corner frequency of the coupled high shelf.", "effect": "Higher shelves only the very top; lower also lifts the upper mids.", "how": "Drag; start around 4 kHz." } },
  "chmp_lc_eq_intensity": { "name": "LC-EQ Intensity", "unit": "dB", "group": "LC-EQ",
    "help": { "what": "High-shelf lift amount; the compensating mid dip follows automatically.", "effect": "Higher adds air on top without mid harshness.", "how": "Drag; 2-5 dB is a gentle starting point." } },
  "chmp_stereo_width":    { "name": "Stereo Width", "unit": "", "group": "Stereo",
    "help": { "what": "Amount of mid/side stereo enhancement above 180 Hz.", "effect": "Higher widens the stereo field; mono sum stays unaffected.", "how": "Drag; keep lows mono by leaving some headroom at 0 for bass-heavy material." } },
  "chmp_bypass":          { "name": "Bypass", "unit": "", "group": "Output",
    "help": { "what": "Hard bypass of all processing.", "effect": "The signal passes through unprocessed.", "how": "Click the switch." } },
  "chmp_warmth":          { "name": "Warmth", "unit": "", "group": "Output",
    "help": { "what": "Amount of parallel analog saturation blended into the output.", "effect": "Higher adds gentle harmonic warmth and density.", "how": "Drag; subtle from 0.1, pronounced near 1. 0 is the clean sound." } }
})JSON";
    if (auto parsed = apc::web::ParamTable::fromJsonText (paramTableJson))
        paramTable = std::move (parsed.value);

    // Preset store (APC preset standards P-03: per-user layout, flat hierarchy)
    const auto layout = apc::makeHostLayout (apc::DataScope::PerUser, "smallbutfine", "ChameleonProcessor");
    if (layout.valid)
    {
        apc::presets::StoreConfig cfg;
        cfg.layout = layout;
        cfg.flat = true;
        cfg.presetExt = ".preset";
        cfg.pluginName = "ChameleonProcessor";
        cfg.appVersion = JucePlugin_VersionString;
        cfg.engineInChunk = true;
        presets = std::make_unique<apc::presets::Store> (cfg);
    }
    else
    {
        DBG ("ChameleonProcessor: preset layout invalid: " + layout.error);
        juce::Logger::writeToLog ("ChameleonProcessor: preset layout invalid: " + layout.error);
    }

    apcParams = std::make_unique<apc::web::ApvtsParams> (apvts, paramTable);

    if (presets != nullptr)
    {
        auto live = apcParams->liveState();
        live.getEngine = [] { auto* o = new juce::DynamicObject(); o->setProperty ("oversampling", 2); return juce::var (o); };
        live.setEngine = [] (const juce::var&) {}; // oversampling is fixed 2x
        presets->setLiveState (std::move (live));
    }

    apcBackend.info.product = "ChameleonProcessor";
    apcBackend.info.manufacturer = "smallbutfine";
    apcBackend.info.version = JucePlugin_VersionString;
    {
        auto* features = new juce::DynamicObject();
        features->setProperty ("themeEnabled", false);
        features->setProperty ("helpMode", false);
        features->setProperty ("presetHierarchy", "flat");
        features->setProperty ("oversampling", true);
        apcBackend.info.features = juce::var (features);
    }
    apcBackend.params = apcParams.get();
    apcBackend.presets = presets.get();
    apcBackend.engineGet = [] (const juce::var&) { auto* o = new juce::DynamicObject(); o->setProperty ("oversampling", 2); return juce::var (o); };
    apcBackend.engineSet = [] (const juce::var&) { auto* o = new juce::DynamicObject(); o->setProperty ("oversampling", 2); return juce::var (o); };
}

ChameleonProcessorAudioProcessor::~ChameleonProcessorAudioProcessor()
{
}

//==============================================================================
const juce::String ChameleonProcessorAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ChameleonProcessorAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool ChameleonProcessorAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool ChameleonProcessorAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double ChameleonProcessorAudioProcessor::getTailLengthSeconds() const
{
    // IIR ringing of the 75 Hz bass lowpass + compressor release decay;
    // measured decay to below -90 dBFS is well inside this (verified via harness)
    return 0.5;
}

void ChameleonProcessorAudioProcessor::updateTunedCoefficients (float midHiTune, float lcEqFreq, float lcEqIntensity)
{
    const float detuneL = 0.992f;
    const float detuneR = 1.008f;

    // Mid-Hi path: highpass at midHiTune Q 0.707, allpass at 0.85 × midHiTune Q 0.9
    *midHiHighpassL.coefficients = *makeHighpass (currentSampleRate, midHiTune * detuneL, 0.707);
    *midHiHighpassR.coefficients = *makeHighpass (currentSampleRate, midHiTune * detuneR, 0.707);
    *midHiAllpassL.coefficients = *makeAllpass (currentSampleRate, midHiTune * 0.85 * detuneL, 0.9);
    *midHiAllpassR.coefficients = *makeAllpass (currentSampleRate, midHiTune * 0.85 * detuneR, 0.9);

    // LC-EQ: high shelf at lcEqFreq Q 0.7 gain = lcEqIntensity dB
    *lcEqHighShelfL.coefficients = *makeHighShelf (currentSampleRate, lcEqFreq * detuneL, 0.7, lcEqIntensity);
    *lcEqHighShelfR.coefficients = *makeHighShelf (currentSampleRate, lcEqFreq * detuneR, 0.7, lcEqIntensity);

    // Auto-coupled dip: freq = max(350, 0.22 × lcEqFreq), Q 0.8, gain = −0.4 × lcEqIntensity
    const float dipFreq = juce::jmax (350.0f, 0.22f * lcEqFreq);
    const float dipGain = -0.4f * lcEqIntensity;
    *lcEqDipL.coefficients = *makePeaking (currentSampleRate, dipFreq * detuneL, 0.8, dipGain);
    *lcEqDipR.coefficients = *makePeaking (currentSampleRate, dipFreq * detuneR, 0.8, dipGain);
}

int ChameleonProcessorAudioProcessor::getNumPrograms()
{
    return 1;
}

int ChameleonProcessorAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ChameleonProcessorAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String ChameleonProcessorAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void ChameleonProcessorAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
ChameleonProcessorAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Bass Gain — 0.0 to 1.0, default 0.4
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::bassGain, "Bass Gain",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.4f));

    // Bass Sound — 0.0 to 1.0 (Soft ↔ Tight), default 0.5
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::bassSound, "Bass Sound",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.5f));

    // Bass Comp Thresh — −30 to 0 dB, default −15
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::bassCompThresh, "Bass Comp Thresh",
        juce::NormalisableRange<float> (-30.0f, 0.0f, 0.1f),
        -15.0f));

    // Mid-Hi Tune — 1 kHz to 10 kHz (log), default 3500 Hz
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::midHiTune, "Mid-Hi Tune",
        juce::NormalisableRange<float> (1000.0f, 10000.0f, 1.0f, 0.3f),
        3500.0f));

    // Process Mix — 0.0 to 1.0, default 0.35
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::processMix, "Process Mix",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.35f));

    // LC-EQ Freq — 2 kHz to 12 kHz (log), default 4000 Hz
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::lcEqFreq, "LC-EQ Freq",
        juce::NormalisableRange<float> (2000.0f, 12000.0f, 1.0f, 0.3f),
        4000.0f));

    // LC-EQ Intensity — 0 to 12 dB, default 3
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::lcEqIntensity, "LC-EQ Intensity",
        juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f),
        3.0f));

    // Stereo Width — 0.0 to 1.0, default 0.3
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::stereoWidth, "Stereo Width",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.3f));

    // Bypass — bool, default false
    layout.add (std::make_unique<juce::AudioParameterBool> (
        ParameterIDs::bypass, "Bypass", false));

    // Warmth — parallel analog saturation amount, default off (clean)
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        ParameterIDs::warmth, "Warmth",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f),
        0.0f));

    return layout;
}

//==============================================================================
void ChameleonProcessorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    // Size parallel-path scratch buffers (processBlock must not allocate)
    bassBuffer.setSize (getTotalNumInputChannels(), samplesPerBlock);
    midHiBuffer.setSize (getTotalNumInputChannels(), samplesPerBlock);

    // Initialize all filters
    bassSoftLowpassL.prepare(spec);
    bassSoftLowpassR.prepare(spec);
    bassTightLowpassL.prepare(spec);
    bassTightLowpassR.prepare(spec);
    midHiHighpassL.prepare(spec);
    midHiHighpassR.prepare(spec);
    midHiAllpassL.prepare(spec);
    midHiAllpassR.prepare(spec);
    lcEqHighShelfL.prepare(spec);
    lcEqHighShelfR.prepare(spec);
    lcEqDipL.prepare(spec);
    lcEqDipR.prepare(spec);
    stereoSideHighpassL.prepare(spec);
    stereoSideAllpassL.prepare(spec);

    // Initialize bass compressor
    bassCompressor.prepare(spec);

    // Warmth oversampler (2x) + latency report
    warmthOversampler.initProcessing ((size_t) samplesPerBlock);
    setLatencySamples ((int) warmthOversampler.getLatencyInSamples());

    // Initialize parameter smoothing (20–50 ms time constants)
    smoothedBassGain.reset (sampleRate, 0.020);
    smoothedBassSound.reset (sampleRate, 0.030);
    smoothedBassCompThresh.reset (sampleRate, 0.050);
    smoothedMidHiTune.reset (sampleRate, 0.030);
    smoothedProcessMix.reset (sampleRate, 0.020);
    smoothedLcEqFreq.reset (sampleRate, 0.050);
    smoothedLcEqIntensity.reset (sampleRate, 0.050);
    smoothedStereoWidth.reset (sampleRate, 0.030);
    smoothedWarmth.reset (sampleRate, 0.030);

    // Set initial parameter values
    smoothedBassGain.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::bassGain)->load());
    smoothedBassSound.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::bassSound)->load());
    smoothedBassCompThresh.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::bassCompThresh)->load());
    smoothedMidHiTune.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::midHiTune)->load());
    smoothedProcessMix.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::processMix)->load());
    smoothedLcEqFreq.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::lcEqFreq)->load());
    smoothedLcEqIntensity.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::lcEqIntensity)->load());
    smoothedStereoWidth.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::stereoWidth)->load());
    smoothedWarmth.setCurrentAndTargetValue (apvts.getRawParameterValue (ParameterIDs::warmth)->load());

    bypassFlag = apvts.getRawParameterValue (ParameterIDs::bypass)->load();

    // Constant-frequency coefficients (bass paths + stereo side chain; sample-rate only)
    {
        const float detuneL = 0.992f;
        const float detuneR = 1.008f;
        *bassSoftLowpassL.coefficients = *makeLowpass (currentSampleRate, 75.0 * detuneL, 0.65);
        *bassSoftLowpassR.coefficients = *makeLowpass (currentSampleRate, 75.0 * detuneR, 0.65);
        *bassTightLowpassL.coefficients = *makeLowpass (currentSampleRate, 125.0 * detuneL, 1.35);
        *bassTightLowpassR.coefficients = *makeLowpass (currentSampleRate, 125.0 * detuneR, 1.35);
        *stereoSideHighpassL.coefficients = *makeHighpass (currentSampleRate, 180.0 * detuneL, 0.707);
        *stereoSideAllpassL.coefficients = *makeAllpass (currentSampleRate, 1200.0 * detuneL, 0.707);
    }

    // Tuned coefficients at the initial parameter values (cached; processBlock
    // only redesigns them when a smoothed parameter actually moves)
    lastMidHiTune = apvts.getRawParameterValue (ParameterIDs::midHiTune)->load();
    lastLcEqFreq = apvts.getRawParameterValue (ParameterIDs::lcEqFreq)->load();
    lastLcEqIntensity = apvts.getRawParameterValue (ParameterIDs::lcEqIntensity)->load();
    updateTunedCoefficients (lastMidHiTune, lastLcEqFreq, lastLcEqIntensity);
}

void ChameleonProcessorAudioProcessor::releaseResources()
{
    // Nothing to release
}

//==============================================================================
namespace
{
// RBJ designs degenerate (NaN) when freq >= Nyquist — hosts may prepare the
// plugin at extreme sample rates (clap-validator tries 1.23 kHz), where tuned
// frequencies of several kHz must be clamped instead.
double nyquistSafeFreq (double sampleRate, double freq)
{
    return juce::jlimit (1.0, juce::jmax (2.0, sampleRate * 0.49), freq);
}
}

juce::dsp::IIR::Coefficients<float>::Ptr
ChameleonProcessorAudioProcessor::makeLowpass (double sampleRate, double freq, double q)
{
    return juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, nyquistSafeFreq (sampleRate, freq), q);
}

juce::dsp::IIR::Coefficients<float>::Ptr
ChameleonProcessorAudioProcessor::makeHighpass (double sampleRate, double freq, double q)
{
    return juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, nyquistSafeFreq (sampleRate, freq), q);
}

juce::dsp::IIR::Coefficients<float>::Ptr
ChameleonProcessorAudioProcessor::makeAllpass (double sampleRate, double freq, double q)
{
    return juce::dsp::IIR::Coefficients<float>::makeAllPass (sampleRate, nyquistSafeFreq (sampleRate, freq), q);
}

juce::dsp::IIR::Coefficients<float>::Ptr
ChameleonProcessorAudioProcessor::makeHighShelf (double sampleRate, double freq, double q, double gainDb)
{
    return juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, nyquistSafeFreq (sampleRate, freq), q, juce::Decibels::decibelsToGain (gainDb));
}

juce::dsp::IIR::Coefficients<float>::Ptr
ChameleonProcessorAudioProcessor::makePeaking (double sampleRate, double freq, double q, double gainDb)
{
    return juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, nyquistSafeFreq (sampleRate, freq), q, juce::Decibels::decibelsToGain (gainDb));
}

//==============================================================================
void ChameleonProcessorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                     juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Meter peaks (read+cleared by the editor timer; race is benign)
    auto bufferPeak = [&buffer] (int channels)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            peak = std::max (peak, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
        return peak;
    };
    const float inPeak = bufferPeak (totalNumInputChannels);
    if (inPeak > inputPeakLevel.get())
        inputPeakLevel.set (inPeak);

    // Hard bypass — read the parameter every block. (Reading the cached
    // bypassFlag here would latch: the flag update below is unreachable
    // while bypassed, so bypass could never be released.)
    const bool bypassed = apvts.getRawParameterValue (ParameterIDs::bypass)->load() > 0.5f;
    bypassFlag = bypassed;

    if (bypassed)
    {
        if (inPeak > outputPeakLevel.get())
            outputPeakLevel.set (inPeak);

        // Clear any extra output channels
        for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
            buffer.clear (i, 0, buffer.getNumSamples());
        return;
    }

    // Read and smooth parameters
    smoothedBassGain.setTargetValue       (apvts.getRawParameterValue (ParameterIDs::bassGain)->load());
    smoothedBassSound.setTargetValue      (apvts.getRawParameterValue (ParameterIDs::bassSound)->load());
    smoothedBassCompThresh.setTargetValue (apvts.getRawParameterValue (ParameterIDs::bassCompThresh)->load());
    smoothedMidHiTune.setTargetValue      (apvts.getRawParameterValue (ParameterIDs::midHiTune)->load());
    smoothedProcessMix.setTargetValue     (apvts.getRawParameterValue (ParameterIDs::processMix)->load());
    smoothedLcEqFreq.setTargetValue       (apvts.getRawParameterValue (ParameterIDs::lcEqFreq)->load());
    smoothedLcEqIntensity.setTargetValue  (apvts.getRawParameterValue (ParameterIDs::lcEqIntensity)->load());
    smoothedStereoWidth.setTargetValue    (apvts.getRawParameterValue (ParameterIDs::stereoWidth)->load());
    smoothedWarmth.setTargetValue         (apvts.getRawParameterValue (ParameterIDs::warmth)->load());

    // Block-rate values for coefficient/compressor parameters.
    // Gain-type parameters (bassGain, bassSound, processMix, stereoWidth) are
    // stepped per sample inside their loops below, so their ramp time is
    // correct in seconds regardless of host block size.
    const float bassCompThresh = smoothedBassCompThresh.getNextValue();
    const float midHiTune      = smoothedMidHiTune.getNextValue();
    const float lcEqFreq       = smoothedLcEqFreq.getNextValue();
    const float lcEqIntensity  = smoothedLcEqIntensity.getNextValue();
    const float warmth         = smoothedWarmth.getNextValue();

    // Update compressor threshold
    bassCompressor.setThreshold (bassCompThresh);
    bassCompressor.setRatio (4.0f);
    bassCompressor.setAttack (0.010f);   // 10 ms
    bassCompressor.setRelease (0.100f);  // 100 ms

    // Tuned coefficients: redesign only when a smoothed parameter actually
    // moved (steady state = zero allocations). Bass/stereo coefficients are
    // constant per sample rate and were set in prepareToPlay.
    {
        const bool midHiChanged = std::abs (midHiTune - lastMidHiTune)
                                    > juce::jmax (0.05f, std::abs (lastMidHiTune) * 0.0005f);
        const bool lcChanged = std::abs (lcEqFreq - lastLcEqFreq)
                                 > juce::jmax (0.5f, std::abs (lastLcEqFreq) * 0.0005f)
                               || std::abs (lcEqIntensity - lastLcEqIntensity) > 0.001f;

        if (midHiChanged || lcChanged)
        {
            updateTunedCoefficients (midHiTune, lcEqFreq, lcEqIntensity);
            lastMidHiTune = midHiTune;
            lastLcEqFreq = lcEqFreq;
            lastLcEqIntensity = lcEqIntensity;
        }
    }

    //==============================================================================
    // Process audio
    const int numSamples = buffer.getNumSamples();

    // Split into channels for per-channel processing
    auto* left  = buffer.getWritePointer (0);
    auto* right = (totalNumInputChannels > 1) ? buffer.getWritePointer (1) : left;

    // Temporary buffers for parallel paths (member scratch buffers, sized in prepareToPlay)
    bassBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
    if (totalNumInputChannels > 1)
        bassBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);
    midHiBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
    if (totalNumInputChannels > 1)
        midHiBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);

    // Per-channel filter application: each channel gets its own filter instance.
    // (Running the L and R filters over the stereo block would cascade them
    //  and bleed state between channels.)
    auto processPerChannel = [numSamples] (juce::AudioBuffer<float>& target,
                                           juce::dsp::IIR::Filter<float>& filterL,
                                           juce::dsp::IIR::Filter<float>& filterR)
    {
        const int channels = target.getNumChannels();
        for (int ch = 0; ch < channels; ++ch)
        {
            float* channelPtr[1] { target.getWritePointer (ch) };
            juce::dsp::AudioBlock<float> sub (channelPtr, 1, 0, (size_t) numSamples);
            juce::dsp::ProcessContextReplacing<float> ctx (sub);
            (ch == 0 ? filterL : filterR).process (ctx);
        }
    };

    // ---- Bass path (parallel) ----
    {
        // Soft path (per channel, L/R detuned filters)
        processPerChannel (bassBuffer, bassSoftLowpassL, bassSoftLowpassR);

        // Tight path: fresh copy of the dry signal into the mid-hi scratch buffer
        midHiBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
        if (totalNumInputChannels > 1)
            midHiBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);

        processPerChannel (midHiBuffer, bassTightLowpassL, bassTightLowpassR);

        // Blend: soft × (1 - bassSound) + tight × bassSound
        auto* bL = bassBuffer.getWritePointer (0);
        auto* bR = (totalNumInputChannels > 1) ? bassBuffer.getWritePointer (1) : bL;
        const auto* tL = midHiBuffer.getReadPointer (0);
        const auto* tR = (totalNumInputChannels > 1) ? midHiBuffer.getReadPointer (1) : tL;
        for (int i = 0; i < numSamples; ++i)
        {
            const float sound = smoothedBassSound.getNextValue();
            bL[i] = bL[i] * (1.0f - sound) + tL[i] * sound;
            if (totalNumInputChannels > 1)
                bR[i] = bR[i] * (1.0f - sound) + tR[i] * sound;
        }

        // Feed-forward compressor on bass path
        juce::dsp::AudioBlock<float> compBlock (bassBuffer);
        juce::dsp::ProcessContextReplacing<float> compContext (compBlock);
        bassCompressor.process (compContext);

        // Apply bass gain (per-sample smoothed)
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = smoothedBassGain.getNextValue();
            bL[i] *= g;
            if (totalNumInputChannels > 1)
                bR[i] *= g;
        }
    }

    // ---- Mid-Hi demasking path (parallel) ----
    {
        // Fresh copy of the dry signal (scratch buffer was reused for the tight bass path)
        midHiBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
        if (totalNumInputChannels > 1)
            midHiBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);

        processPerChannel (midHiBuffer, midHiHighpassL, midHiHighpassR);
        processPerChannel (midHiBuffer, midHiAllpassL, midHiAllpassR);

        // Apply process mix
        auto* mL = midHiBuffer.getWritePointer (0);
        auto* mR = (totalNumInputChannels > 1) ? midHiBuffer.getWritePointer (1) : mL;
        for (int i = 0; i < numSamples; ++i)
        {
            const float mix = smoothedProcessMix.getNextValue();
            mL[i] *= mix;
            if (totalNumInputChannels > 1)
                mR[i] *= mix;
        }
    }

    // ---- Parallel summation: dry + bass + mid-hi ----
    for (int i = 0; i < numSamples; ++i)
    {
        left[i]  = left[i]  + bassBuffer.getSample (0, i) + midHiBuffer.getSample (0, i);
        if (totalNumInputChannels > 1)
            right[i] = right[i] + bassBuffer.getSample (1, i) + midHiBuffer.getSample (1, i);
    }

    // ---- LC-EQ (serial) ----
    {
        processPerChannel (buffer, lcEqHighShelfL, lcEqHighShelfR);
        processPerChannel (buffer, lcEqDipL, lcEqDipR);
    }

    // ---- Stereo expander (stereo only) ----
    if (totalNumInputChannels > 1)
    {
        // M/S encode
        for (int i = 0; i < numSamples; ++i)
        {
            const float m = (left[i] + right[i]) * 0.5f;
            const float s = (left[i] - right[i]) * 0.5f;

            // Side chain: highpass -> allpass applied to S (per-sample)
            float sideProc = s;
            float* sideChannels[1] { &sideProc };
            juce::dsp::AudioBlock<float> sideTmp (sideChannels, 1, 0, 1);
            juce::dsp::ProcessContextReplacing<float> sideCtx (sideTmp);
            stereoSideHighpassL.process (sideCtx);
            stereoSideAllpassL.process (sideCtx);
            sideProc = sideTmp.getChannelPointer (0)[0];

            // S′ = S + sidechain × stereoWidth (per-sample smoothed)
            const float sPrime = s + sideProc * smoothedStereoWidth.getNextValue();

            // Decode: L = M + S′, R = M − S′
            left[i]  = m + sPrime;
            right[i] = m - sPrime;
        }
    }
    else
    {
        // Mono: clear second output channel if present
        for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
            buffer.clear (i, 0, buffer.getNumSamples());
    }

    // ---- Analog warmth: parallel oversampled soft saturation ----
    // The blend happens in the oversampled domain (dry + warmth*(saturated-dry)),
    // so the signal always travels the oversampled path and the reported
    // latency is always correct; warmth 0 is the clean signal, just delayed
    // by the (DAW-compensated) oversampler latency.
    {
        bassBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
        if (totalNumOutputChannels > 1)
            bassBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);

        juce::dsp::AudioBlock<float> wetBlock (bassBuffer);
        auto upBlock = warmthOversampler.processSamplesUp (wetBlock);

        const float k = 1.0f + 3.5f * warmth;
        const float invK = 1.0f / k;
        for (size_t ch = 0; ch < upBlock.getNumChannels(); ++ch)
        {
            auto* data = upBlock.getChannelPointer (ch);
            for (size_t i = 0; i < upBlock.getNumSamples(); ++i)
            {
                const float dryUp = data[i];
                const float wetUp = std::tanh (k * dryUp) * invK;
                data[i] = dryUp + warmth * (wetUp - dryUp);
            }
        }

        warmthOversampler.processSamplesDown (wetBlock);

        buffer.copyFrom (0, 0, bassBuffer, 0, 0, numSamples);
        if (totalNumOutputChannels > 1)
            buffer.copyFrom (1, 0, bassBuffer, 1, 0, numSamples);
    }

    const float outPeak = bufferPeak (totalNumOutputChannels);
    if (outPeak > outputPeakLevel.get())
        outputPeakLevel.set (outPeak);

    juce::ignoreUnused (midiMessages);
}

//==============================================================================
bool ChameleonProcessorAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* ChameleonProcessorAudioProcessor::createEditor()
{
    return new ChameleonProcessorAudioProcessorEditor (*this);
}

//==============================================================================
void ChameleonProcessorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // apc-preset/1.0 chunk (ui-kit-native.md §5) when the preset store exists;
    // legacy APVTS XML otherwise.
    if (presets != nullptr)
    {
        if (auto r = presets->serializeChunk())
        {
            destData.append (r.value.data(), r.value.size());
            return;
        }
        else
        {
            juce::Logger::writeToLog ("ChameleonProcessor: serializeChunk failed: " + r.error.message);
        }
    }

    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ChameleonProcessorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (presets != nullptr && apc::presets::Store::looksLikeChunk (data, (size_t) sizeInBytes))
    {
        if (auto r = presets->restoreChunk (data, (size_t) sizeInBytes))
            return;

        juce::Logger::writeToLog ("ChameleonProcessor: restoreChunk failed");
        return;
    }

    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChameleonProcessorAudioProcessor();
}
