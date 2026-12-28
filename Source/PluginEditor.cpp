#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.hpp"
#include "BinaryData.h"
#include <memory>

//==============================================================================
namespace
{
std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url)
{
    const auto path = url == "/" ? juce::String ("index.html")
                                 : url.fromFirstOccurrenceOf ("/", false, false);

    // JUCE's binary-data builder names a source by its file name with '.' -> '_'
    // and every other non-alphanumeric character REMOVED ("apc-core.css" becomes
    // "apccore_css", "preset-browser.html" becomes "presetbrowser_html").
    auto nameFor = [] (const juce::String& p)
    {
        return p.replaceCharacter ('.', '_')
                .retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
    };

    const char* data = nullptr;
    int size = 0;
    // JUCE binary-data names may keep the path or just the file name: try both.
    if ((data = BinaryData::getNamedResource (nameFor (path).toRawUTF8(), size)) == nullptr)
        data = BinaryData::getNamedResource (nameFor (juce::File (path).getFileName()).toRawUTF8(), size);

    if (data == nullptr)
        return std::nullopt;

    juce::String mime = "text/html";
    if (path.endsWithIgnoreCase (".css"))       mime = "text/css";
    else if (path.endsWithIgnoreCase (".js"))   mime = "text/javascript";
    else if (path.endsWithIgnoreCase (".woff2")) mime = "font/woff2";
    else if (path.endsWithIgnoreCase (".json")) mime = "application/json";
    else if (path.endsWithIgnoreCase (".svg"))  mime = "image/svg+xml";

    return juce::WebBrowserComponent::Resource {
        std::vector<std::byte> ((const std::byte*) data, (const std::byte*) data + size),
        mime };
}

#if APC_UI_KIT
// Floating preset browser window: native title bar, close hides (the WebView
// stays alive for a fast reopen; the editor destructor tears everything down).
class PresetBrowserWindow : public juce::DocumentWindow
{
public:
    PresetBrowserWindow()
        : juce::DocumentWindow ("ChameleonProcessor - Presets",
                                juce::Colour (0xFF141414),
                                juce::DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true);
    }

    void closeButtonPressed() override { setVisible (false); }
};
#endif
}

//==============================================================================
ChameleonProcessorAudioProcessorEditor::ChameleonProcessorAudioProcessorEditor (ChameleonProcessorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Set window size matching the design plate (960 × 224 px @ 1×)
    setSize (kPlateW, kPlateH);

    // CRITICAL: Create WebBrowserComponent with WebView2 backend
    webView = std::make_unique<juce::WebBrowserComponent> (
#if APC_UI_KIT
        apc::web::addApcNativeFunctions (
#endif
        juce::WebBrowserComponent::Options {}
            .withBackend (
#if JUCE_WINDOWS
                    juce::WebBrowserComponent::Options::Backend::webview2
#else
                    // WebView2 doesn't exist off Windows (JUCE reports these
                    // options unsupported there); use WebKit/default instead.
                    juce::WebBrowserComponent::Options::Backend::defaultBackend
#endif
                )
            .withWinWebView2Options (
                juce::WebBrowserComponent::Options::WinWebView2 {}
                    .withUserDataFolder (juce::File::getSpecialLocation(juce::File::tempDirectory))
                    .withBackgroundColour (juce::Colour (0x0a0a0aFF))) // match plate — kills drag-flash
            .withNativeIntegrationEnabled()
            .withOptionsFrom (bassGainRelay)
            .withOptionsFrom (bassSoundRelay)
            .withOptionsFrom (bassCompThreshRelay)
            .withOptionsFrom (midHiTuneRelay)
            .withOptionsFrom (processMixRelay)
            .withOptionsFrom (lcEqFreqRelay)
            .withOptionsFrom (lcEqIntensityRelay)
            .withOptionsFrom (stereoWidthRelay)
            .withOptionsFrom (bypassRelay)
            .withOptionsFrom (warmthRelay)
            .withResourceProvider ([] (const juce::String& url) { return getResource (url); })
            // Preset UI scales
            .withNativeFunction ("setUiScale",
                [this] (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.size() > 0)
                        setUiScaleAndSize ((double) args[0]);
                    complete ({});
                })
            // In-page corner grip
            .withNativeFunction ("resizeGripStart",
                [this] (const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    gripStartW = getWidth();
                    gripStartH = getHeight();
                    complete ({});
                })
            .withNativeFunction ("resizeGrip",
                [this] (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (args.size() >= 1 && gripStartW > 0)
                    {
                        const int lo = juce::roundToInt (kPlateW * kMinUiScale);
                        const int hi = juce::roundToInt (kPlateW * kMaxUiScale);
                        const int newW = juce::jlimit (lo, hi, gripStartW + (int) args[0]);
                        setSize (newW, juce::roundToInt (newW / kAspect));
                    }
                    complete ({});
                })
            .withNativeFunction ("resizeGripEnd",
                [this] (const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    gripStartW = gripStartH = 0;
                    complete ({});
                })
            .withNativeFunction ("getUiPrefs",
                [this] (const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    auto* prefs = new juce::DynamicObject();
                    prefs->setProperty ("uiScale",
                        (double) audioProcessor.apvts.state.getProperty ("uiScale", 1.0));
                    complete (juce::var (prefs));
                })
#if APC_UI_KIT
            // Floating preset browser: the 60x14 strip cannot host the kit's
            // in-page sheet, so the chip toggles this OS window instead.
            .withNativeFunction ("apcTogglePresetWindow",
                [this] (const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
                {
                    if (presetBrowserWindow != nullptr && presetBrowserWindow->isVisible())
                        presetBrowserWindow->setVisible (false);
                    else
                        openPresetBrowserWindow();
                    complete ({});
                })
#endif
#if APC_UI_KIT
        , apcBridge)
#endif
    );

    addAndMakeVisible (*webView);

    // CRITICAL: Create parameter attachments AFTER WebBrowserComponent
    bassGainAttachment       = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::bassGain),       bassGainRelay,       nullptr);
    bassSoundAttachment      = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::bassSound),      bassSoundRelay,      nullptr);
    bassCompThreshAttachment = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::bassCompThresh), bassCompThreshRelay, nullptr);
    midHiTuneAttachment      = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::midHiTune),      midHiTuneRelay,      nullptr);
    processMixAttachment     = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::processMix),     processMixRelay,     nullptr);
    lcEqFreqAttachment       = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::lcEqFreq),       lcEqFreqRelay,       nullptr);
    lcEqIntensityAttachment  = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::lcEqIntensity),  lcEqIntensityRelay,  nullptr);
    stereoWidthAttachment    = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::stereoWidth),    stereoWidthRelay,    nullptr);
    bypassAttachment         = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::bypass),         bypassRelay,         nullptr);
    warmthAttachment         = std::make_unique<juce::WebSliderParameterAttachment> (*audioProcessor.apvts.getParameter (ParameterIDs::warmth),         warmthRelay,         nullptr);

    // Resizable window — corner drag via in-page grip + preset scales, aspect locked
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (kPlateW * kMinUiScale), juce::roundToInt (kPlateH * kMinUiScale),
                     juce::roundToInt (kPlateW * kMaxUiScale), juce::roundToInt (kPlateH * kMaxUiScale));
    if (auto* bc = getConstrainer())
        bc->setFixedAspectRatio (kAspect);

    // Restore persisted UI scale, then size the window
    const double uiScale = juce::jlimit (kMinUiScale, kMaxUiScale,
        (double) audioProcessor.apvts.state.getProperty ("uiScale", 1.0));
    setSize (juce::roundToInt (kPlateW * uiScale), juce::roundToInt (kPlateH * uiScale));

    // Size the WebView explicitly: the final setSize() above may be a no-op
    // (same size as the constructor's opening setSize), in which case
    // resized() never fires again and the WebView would keep 0x0 bounds
    // (blank UI until the user resizes the window).
    webView->setBounds (getLocalBounds());

    // CRITICAL: Load embedded web content (NOT data URI!)
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

#if APC_UI_KIT
    // AFTER goToURL: on some platforms the JUCE JS side does not exist before the first navigation.
    apcBridge.attach (*webView);
    // apc.ui.setScale (kit gripper / scale steps) -> same resize path as "setUiScale".
    audioProcessor.apcBackend.setScale = [this] (const juce::var& a)
    {
        const double s = juce::jlimit (kMinUiScale, kMaxUiScale, (double) a.getProperty ("scale", 1.0));
        setUiScaleAndSize (s);
        auto* o = new juce::DynamicObject();
        o->setProperty ("scale", s);
        return juce::var (o);
    };
#endif

    startTimerHz (30); // meter updates match METER_HZ in index.html
}

void ChameleonProcessorAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr)
        return;

    const float inPeak  = audioProcessor.inputPeakLevel.exchange (0.0f);
    const float outPeak = audioProcessor.outputPeakLevel.exchange (0.0f);

    webView->evaluateJavascript ("if (window.apcUpdateMeter) apcUpdateMeter("
                                  + juce::String (inPeak) + "," + juce::String (outPeak) + ");");
}

ChameleonProcessorAudioProcessorEditor::~ChameleonProcessorAudioProcessorEditor()
{
#if APC_UI_KIT
    // the backend outlives the editor: never leave a lambda that captures `this` behind
    audioProcessor.apcBackend.setScale = nullptr;
#endif
}

void ChameleonProcessorAudioProcessorEditor::setUiScaleAndSize (double s)
{
    s = juce::jlimit (kMinUiScale, kMaxUiScale, s);
    audioProcessor.apvts.state.setProperty ("uiScale", s, nullptr);
    setSize (juce::roundToInt (kPlateW * s), juce::roundToInt (kPlateH * s));
}

void ChameleonProcessorAudioProcessorEditor::snapWindowToAspect()
{
    if (getWidth() <= 0 || getHeight() <= 0)
        return;

    const double current = (double) getWidth() / (double) getHeight();
    if (std::abs (current - kAspect) < 0.001)
        return;

    setSize (getWidth(), juce::roundToInt (getWidth() / kAspect));
}

//==============================================================================
void ChameleonProcessorAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void ChameleonProcessorAudioProcessorEditor::visibilityChanged()
{
    juce::AudioProcessorEditor::visibilityChanged();

    // Hosts may show the editor without a size change (already at target
    // size from construction); re-assert WebView bounds so it paints.
    if (webView != nullptr && isVisible())
        webView->setBounds (getLocalBounds());
}

void ChameleonProcessorAudioProcessorEditor::resized()
{
    // resized() fires from setSize() in the constructor, before webView exists
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());

    snapWindowToAspect();
}

#if APC_UI_KIT
void ChameleonProcessorAudioProcessorEditor::openPresetBrowserWindow()
{
    if (presetBrowserWindow != nullptr)
    {
        presetBrowserWindow->setVisible (true);
        presetBrowserWindow->toFront (true);
        return;
    }

    presetBrowserBridge = std::make_unique<apc::web::ApcBridge> (audioProcessor.apcBackend);

    presetBrowserWebView = std::make_unique<juce::WebBrowserComponent> (
        apc::web::addApcNativeFunctions (
            juce::WebBrowserComponent::Options {}
                .withBackend (
#if JUCE_WINDOWS
                    juce::WebBrowserComponent::Options::Backend::webview2
#else
                    // WebView2 doesn't exist off Windows (JUCE reports these
                    // options unsupported there); use WebKit/default instead.
                    juce::WebBrowserComponent::Options::Backend::defaultBackend
#endif
                )
                .withWinWebView2Options (
                    juce::WebBrowserComponent::Options::WinWebView2 {}
                        .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory))
                        .withBackgroundColour (juce::Colour (0xFF141414)))
                .withNativeIntegrationEnabled()
                .withResourceProvider ([] (const juce::String& url) { return getResource (url); })
            , *presetBrowserBridge));

    presetBrowserWebView->goToURL (
        juce::WebBrowserComponent::getResourceProviderRoot() + "preset-browser.html");

    // Route this bridge's events to the browser webview. Deliberately NO
    // param polling: the main page's bridge owns that, and this page has no
    // controls. Preset-store events still arrive via this bridge's own store
    // listener, so the browser tracks preset changes made elsewhere.
    juce::Component::SafePointer<juce::WebBrowserComponent> safeWebView (presetBrowserWebView.get());
    presetBrowserBridge->setEmitter ([safeWebView] (const std::string& event, const juce::var& payload)
    {
        if (auto* b = safeWebView.getComponent())
            b->emitEventIfBrowserIsVisible (juce::Identifier ("apc." + event), payload);
    });
    presetBrowserBridge->kickRescanIfNeeded();

    presetBrowserWindow = std::make_unique<PresetBrowserWindow>();
    presetBrowserWindow->setContentNonOwned (presetBrowserWebView.get(), false);
    presetBrowserWindow->setResizable (true, false);
    presetBrowserWindow->setResizeLimits (420, 320, 1600, 1200);

    // Beside the editor when there is room; centred on it (clamped to the
    // display) otherwise.
    const auto editorBounds = getScreenBounds();
    auto& displays = juce::Desktop::getInstance().getDisplays();
    auto userArea = displays.getPrimaryDisplay()->userArea;
    if (auto* display = displays.getDisplayForRect (editorBounds, false))
        userArea = display->userArea;

    const int w = 560, h = 420;
    int x = editorBounds.getRight() + 12;
    int y = editorBounds.getY();
    if (x + w > userArea.getRight())
    {
        x = editorBounds.getCentreX() - w / 2;
        y = editorBounds.getCentreY() - h / 2;
    }
    presetBrowserWindow->setBounds (
        juce::jlimit (userArea.getX(), juce::jmax (userArea.getX(), userArea.getRight() - w), x),
        juce::jlimit (userArea.getY(), juce::jmax (userArea.getY(), userArea.getBottom() - h), y),
        w, h);

    presetBrowserWindow->setVisible (true);
    presetBrowserWindow->toFront (true);
}
#endif
