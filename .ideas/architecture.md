# DSP Architecture Specification — ChameleonProcessor

Reference topology: SPL Vitalizer (see `B:\dev\github\vitaly\SPLVitalizer`), minus the
tube drive stage. All stages are linear — **no saturation, no oversampling** (the
reference's 2x oversampling existed only for its nonlinear input stage).

## Core Components

- **Biquad filter bank** — RBJ Audio EQ Cookbook designs (lowpass, highpass, allpass,
  peaking, high-shelf), Transposed Direct Form II, one instance per channel per filter.
- **Bass path** (parallel branch) —
  - Soft lowpass: 75 Hz, Q 0.65
  - Tight lowpass: 125 Hz, Q 1.35
  - Soft↔Tight crossfade by `bassSound`
  - Feed-forward peak compressor: threshold from `bassCompThresh`, fixed ratio 4:1,
    attack 10 ms, release 100 ms
- **Mid-Hi demasking path** (parallel branch) —
  - Highpass at `midHiTune`, Q 0.707
  - Allpass at 0.85 × `midHiTune`, Q 0.9 (phase-shift for psychoacoustic unmasking)
- **Parallel summation** — dry + bass × `bassGain` + mid-hi × `processMix`
- **LC-EQ** (serial, native rate) —
  - High shelf at `lcEqFreq`, Q 0.7, gain = `lcEqIntensity` dB
  - Auto-coupled peaking dip at max(350 Hz, 0.22 × `lcEqFreq`), Q 0.8,
    gain = −0.4 × `lcEqIntensity` dB
- **Stereo expander** (stereo only) —
  - M/S encode: M = (L+R)/2, S = (L−R)/2
  - Side chain: highpass 180 Hz → allpass 1200 Hz
  - S′ = S + sidechain × `stereoWidth`; decode L = M + S′, R = M − S′
- **Channel tolerance** — inherited vintage character: L/R filter frequencies detuned
  ±0.8% (0.992 / 1.008) like analog component tolerance
- **Parameter smoothing** — all continuous parameters smoothed (~20–50 ms) to prevent
  zipper noise; filter coefficient updates declicked
- **Hard bypass** — atomic read, early return

## Processing Chain

```
        ┌──────────────── dry ───────────────────────────────────────────┐
        │                                                                 │
Input ──┼── Bass: ┬─ Soft LP (75 Hz, Q 0.65) ─┐                          │   ┌────────────┐   ┌───────────────────┐
        │         └─ Tight LP (125 Hz, Q 1.35)┴→ blend → Bass Comp ──× bassGain ─┤          │   │                   │
        │                                                                  ├─→ sum ─→ │  LC-EQ    │ → │  Stereo Expander  │ → Output
        └── Mid-Hi: HP (midHiTune) → AP (0.85 × midHiTune) ─────────× processMix ┘          │   │                   │
                                      (shelf @ lcEqFreq + coupled dip)  └────────────┘   └───────────────────┘
```

All filters run at the native sample rate. Mono input is supported (bass/mid-hi/LC-EQ
process per channel; the expander is stereo-only and skipped for mono).

## Parameter Mapping

| Parameter | Component | Function | Range |
|-----------|-----------|----------|-------|
| `chmp_bass_gain` | Parallel sum | Bass path level | 0.0 – 1.0 |
| `chmp_bass_sound` | Bass blend | Soft ↔ Tight crossfade | 0.0 – 1.0 |
| `chmp_bass_comp_thresh` | Bass compressor | Detection threshold | −30 – 0 dB |
| `chmp_mid_hi_tune` | Mid-Hi HP + AP | Demasking frequency (HP = tune, AP = 0.85 × tune) | 1 – 10 kHz |
| `chmp_process_mix` | Parallel sum | Mid-Hi path level | 0.0 – 1.0 |
| `chmp_lc_eq_freq` | LC-EQ shelf + dip | Shelf corner; dip at max(350, 0.22 × freq) | 2 – 12 kHz |
| `chmp_lc_eq_intensity` | LC-EQ shelf + dip | Shelf boost; dip = −0.4 × intensity | 0 – 12 dB |
| `chmp_stereo_width` | Stereo expander | Side-chain gain into S | 0.0 – 1.0 |
| `chmp_bypass` | Global | Hard bypass | Off / On |

## Complexity Assessment

**Score: 3 (Advanced)**

**Rationale:** multi-band parallel topology with three summed paths, mid/side stereo
processing, a feed-forward dynamics stage, phase-shift (allpass) networks, and coupled
EQ curves (dip tracks shelf frequency and gain). Mitigating factors: a complete
reference implementation exists (SPLVitalizer), every stage is a standard linear
filter or simple envelope detector, and removing the drive stage also removes the
oversampling requirement — the whole chain runs at native rate.
