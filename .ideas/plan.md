# Implementation Plan — ChameleonProcessor

## Complexity Score: 3

## Implementation Strategy

**Phased implementation** (score ≥ 3). The reference DSP (SPLVitalizer) is used as
the algorithmic blueprint; the drive stage and its oversampling wrapper are dropped.

### Phase 4.1.1: Core Processing
- [ ] Plugin skeleton: processor, APVTS parameter layout (9 parameters from
      `parameter-spec.md`), cached parameter snapshot + smoothing
- [ ] Biquad filter bank (RBJ designs, TDF-II) with per-channel state
- [ ] Bass path: dual lowpass, Soft↔Tight blend, feed-forward compressor
- [ ] Mid-Hi path: highpass + allpass demasking network
- [ ] Parallel summation (dry + bass × bassGain + midHi × processMix)

### Phase 4.1.2: Full Chain
- [ ] LC-EQ: high shelf + auto-coupled mid dip
- [ ] Stereo expander: M/S encode, filtered side chain, width blend, decode
- [ ] L/R tolerance detune (±0.8%) on all per-channel filters
- [ ] Hard bypass (atomic read)

### Phase 4.1.3: Optimization & Polish
- [ ] Real-time safety: no allocations/locks/IO in `processBlock`, denormal guard,
      `apc validate rt` clean
- [ ] Coefficient smoothing / declicking for tuned filters (midHiTune, lcEqFreq)
- [ ] State (getStateInformation / setStateInformation) and preset integration
- [ ] Audio validation gates (`apc audio`) + pluginval

## Dependencies

**Required JUCE modules:**
- juce_audio_basics
- juce_audio_processors
- juce_dsp

**Optional:**
- juce_gui_basics (editor shell)
- WebView2 SDK (only if UI framework = webview)

## Risk Assessment

**High Risk:**
- Mono compatibility of the stereo expander — side-chain energy survives mono sum
  differently; must verify with mono-summed audio tests
- Phase interaction between the three parallel paths — the mid-hi allpass against the
  dry path can comb-filter if the tune frequency is set low; needs sweep validation

**Medium Risk:**
- Filter coefficient updates while audio runs (midHiTune, lcEqFreq are continuously
  automated) — coefficient smoothing or per-block re-design with declicking
- Coupled LC-EQ dip tracking (dip frequency/gain derive from two parameters)

**Low Risk:**
- Biquad implementations (RBJ cookbook, reference code exists)
- Bass compressor (fixed ratio and time constants, only threshold is exposed)
- Parallel summation and bypass logic
