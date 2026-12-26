#pragma once

//==============================================================================
// Parameter IDs for ChameleonProcessor
// Mirrors .ideas/parameter-spec.md (all lowercase snake_case, chmp_ prefix)
namespace ParameterIDs
{
    inline constexpr const char* bassGain       = "chmp_bass_gain";
    inline constexpr const char* bassSound      = "chmp_bass_sound";
    inline constexpr const char* bassCompThresh = "chmp_bass_comp_thresh";
    inline constexpr const char* midHiTune      = "chmp_mid_hi_tune";
    inline constexpr const char* processMix     = "chmp_process_mix";
    inline constexpr const char* lcEqFreq       = "chmp_lc_eq_freq";
    inline constexpr const char* lcEqIntensity  = "chmp_lc_eq_intensity";
    inline constexpr const char* stereoWidth    = "chmp_stereo_width";
    inline constexpr const char* bypass         = "chmp_bypass";
    inline constexpr const char* warmth         = "chmp_warmth";
}
