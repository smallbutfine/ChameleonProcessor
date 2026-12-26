#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "ParameterIDs.hpp"

#if APC_UI_KIT
 #include "apc/juce/ApcWebBridge.h"
#endif

//==============================================================================
/**
    ChameleonProcessorAudioProcessorEditor — WebView2-based editor.
    Member declaration order is CRITICAL: Relays → WebView → Attachments
    (prevents DAW crashes on unload).
*/
class ChameleonProcessorAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                                  private juce::Timer
{
public:
    ChameleonProcessorAudioProcessorEditor (ChameleonProcessorAudioProcessor&);
    ~ChameleonProcessorAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void timerCallback() override;

private:
    ChameleonProcessorAudioProcessor& audioProcessor;

    // UI layout contract (from Design/v4-ui-map.json)
    static constexpr int    kPlateW      = 960;   // 60 cells × 16 px
    static constexpr int    kPlateH      = 224;   // 14 cells × 16 px
    static constexpr double kAspect      = (double) kPlateW / (double) kPlateH;
    static constexpr double kMinUiScale  = 0.5;
    static constexpr double kMaxUiScale  = 3.0;

    void snapWindowToAspect();
    void setUiScaleAndSize (double s);

#if APC_UI_KIT
    // Floating preset browser (the 60x14 strip is too small for the in-page
    // sheet; the chip opens this OS window instead). Declaration order matters:
    // the window is destroyed first, then the webview it points at, then the
    // bridge that serves the webview.
    void openPresetBrowserWindow();
    std::unique_ptr<apc::web::ApcBridge> presetBrowserBridge;
    std::unique_ptr<juce::WebBrowserComponent> presetBrowserWebView;
    std::unique_ptr<juce::DocumentWindow> presetBrowserWindow;
#endif

    int gripStartW = 0;
    int gripStartH = 0;

    // ══════════════════════════════════════════════════════════════════════
    // CRITICAL: Member Declaration Order (Prevents DAW Crashes)
    // CORRECT ORDER: Relays → WebView → Attachments
    // ══════════════════════════════════════════════════════════════════════

    // 1. PARAMETER RELAYS FIRST (destroyed last)
    juce::WebSliderRelay bassGainRelay       { ParameterIDs::bassGain };
    juce::WebSliderRelay bassSoundRelay      { ParameterIDs::bassSound };
    juce::WebSliderRelay bassCompThreshRelay { ParameterIDs::bassCompThresh };
    juce::WebSliderRelay midHiTuneRelay      { ParameterIDs::midHiTune };
    juce::WebSliderRelay processMixRelay     { ParameterIDs::processMix };
    juce::WebSliderRelay lcEqFreqRelay       { ParameterIDs::lcEqFreq };
    juce::WebSliderRelay lcEqIntensityRelay  { ParameterIDs::lcEqIntensity };
    juce::WebSliderRelay stereoWidthRelay    { ParameterIDs::stereoWidth };
    juce::WebSliderRelay bypassRelay         { ParameterIDs::bypass };
    juce::WebSliderRelay warmthRelay         { ParameterIDs::warmth };

#if APC_UI_KIT
    // 1b. UI KIT BRIDGE: after the relays, BEFORE the webView (destroyed after
    // the webView whose native-function lambdas call into it). The backend
    // itself lives in the processor.
    apc::web::ApcBridge apcBridge { audioProcessor.apcBackend };
#endif

    // 2. WEBVIEW SECOND (destroyed middle)
    std::unique_ptr<juce::WebBrowserComponent> webView;

    // 3. PARAMETER ATTACHMENTS LAST (destroyed first)
    std::unique_ptr<juce::WebSliderParameterAttachment> bassGainAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> bassSoundAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> bassCompThreshAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> midHiTuneAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> processMixAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> lcEqFreqAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> lcEqIntensityAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> stereoWidthAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> bypassAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> warmthAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChameleonProcessorAudioProcessorEditor)
};
