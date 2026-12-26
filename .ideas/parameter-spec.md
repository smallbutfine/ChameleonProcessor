# ChameleonProcessor — Parameter Specification

Control set mirrors the SPL Vitalizer topology. The core stages are clean/linear;
the optional Warmth stage adds gentle parallel oversampled saturation (default off).

Parameter IDs use the `chmp_` prefix (all lowercase, snake_case) to avoid host
parameter-ID conflicts.

| ID | Name | Type | Range | Default | Unit |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `chmp_bass_gain` | Bass Gain | Float | 0.0 – 1.0 | 0.4 | — |
| `chmp_bass_sound` | Bass Sound | Float | 0.0 – 1.0 | 0.5 | Soft ↔ Tight |
| `chmp_bass_comp_thresh` | Bass Comp Thresh | Float | −30 – 0 | −15 | dB |
| `chmp_mid_hi_tune` | Mid-Hi Tune | Float | 1000 – 10000 | 3500 | Hz |
| `chmp_process_mix` | Process Mix | Float | 0.0 – 1.0 | 0.35 | — |
| `chmp_lc_eq_freq` | LC-EQ Freq | Float | 2000 – 12000 | 4000 | Hz |
| `chmp_lc_eq_intensity` | LC-EQ Intensity | Float | 0 – 12 | 3 | dB |
| `chmp_stereo_width` | Stereo Width | Float | 0.0 – 1.0 | 0.3 | — |
| `chmp_bypass` | Bypass | Bool | Off / On | Off | — |
| `chmp_warmth` | Warmth | Float | 0.0 – 1.0 | 0.0 | — |

## Notes

- **Bass Gain** — level of the parallel bass path.
- **Bass Sound** — morphs the bass character from Soft (warm, round) to Tight
  (punchy, controlled).
- **Bass Comp Thresh** — threshold of the feed-forward bass compressor.
- **Mid-Hi Tune** — center frequency of the mid-high demasking network (log scale).
- **Process Mix** — amount of the mid-hi demasking path.
- **LC-EQ Freq** — corner of the coupled high shelf (log scale); the mid dip is
  auto-coupled to the intensity.
- **LC-EQ Intensity** — high-shelf boost amount; the compensating mid dip follows.
- **Stereo Width** — mid/side stereo expansion amount.
- **Bypass** — hard bypass of all processing.
- **Warmth** — amount of the parallel analog saturation blend (2x oversampled
  soft-clip, gentle glue character); 0 = clean signal untouched.
