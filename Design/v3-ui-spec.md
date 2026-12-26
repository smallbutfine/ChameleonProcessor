# UI Specification v3 — ChameleonProcessor

Generated from `v3-ui-map.json` (the contract — this file is human-readable reference).

Changes from v2: smaller knobs (3.5 cells) with wider gaps and a 9px caption clamp
(labels no longer touch), VU meters reshaped from square to landscape 108×60 px
(dial fills the cell), plate tightened to 960×224.

## Layout

- **Window / plate:** 60 × 14 cells = 960 × 224 px @ 16 px cells — wide one-rack-unit strip
- **Mode:** `scalable` — resizable, aspect-locked, corner gripper, scale range 0.5–3.0, letterbox fill `--surface`
- **Sections** (left → right, signal flow):
  1. **mast** (full width, top) — nameplate: "CHAMELEON PROCESSOR" left, version `v0.0.0` right
  2. **BASS** (14 cells) — Gain, Soft/Tight, Comp Thresh
  3. **MID-HI** (10) — Tune, Process
  4. **LC-EQ** (10) — Freq, Intensity
  5. **STEREO** (6) — Width
  6. **OUT** (15) — centered Bypass switch, IN / OUT VU meters (108 × 60 px each, landscape)

## Controls

| Parameter | Type | Component | Section | Label | Range | Default |
|-----------|------|-----------|---------|-------|-------|---------|
| `chmp_bass_gain` | Float | knob | BASS | GAIN | 0.0–1.0 | 0.40 |
| `chmp_bass_sound` | Float | knob | BASS | SOFT/TIGHT | 0.0–1.0 | 0.50 |
| `chmp_bass_comp_thresh` | Float | knob | BASS | COMP THRESH | −30–0 dB | −15 dB |
| `chmp_mid_hi_tune` | Float | knob | MID-HI | TUNE | 1–10 kHz | 3.5 kHz |
| `chmp_process_mix` | Float | knob | MID-HI | PROCESS | 0.0–1.0 | 0.35 |
| `chmp_lc_eq_freq` | Float | knob | LC-EQ | FREQ | 2–12 kHz | 4 kHz |
| `chmp_lc_eq_intensity` | Float | knob | LC-EQ | INTENSITY | 0–12 dB | 3 dB |
| `chmp_stereo_width` | Float | knob | STEREO | WIDTH | 0.0–1.0 | 0.30 |
| `chmp_bypass` | Bool | psw (toggle) | OUT | BYPASS | Off/On | Off |

Non-parameter elements: `version` label (binds to `JucePlugin_VersionString` at impl).

## Canvases

| ID | Kind | Position | Production element |
|----|------|----------|-------------------|
| `meter_in` | vu-meter | OUT, left | VU-style needle meter drawn by plugin UI JS, fed by viz meter events (`data-meter="in"`); amber safe zone, red clip lamp |
| `meter_out` | vu-meter | OUT, right | VU-style needle meter drawn by plugin UI JS, fed by viz meter events (`data-meter="out"`); amber safe zone, red clip lamp |

## Color Palette

- Plate: `#141414` matte black · panels `#1c1c1c` · control bodies `#242424`
- Ink: `#f2f2f2` white silkscreen · labels `#d0d0d0` · micro `#9a9a9a`
- Accent: `#ffb000` amber — value arcs, active states, VU safe zone
- Clip: `#e0482d` · VU dial face: `#0e0e0e` (`--day-meter-face`)

## Style Notes

- Vintage hardware: black faceplate, white silkscreen captions, compact knobs, wide VU dials
- Knob captions clamped to 9px (`--t-label: max(9px, .5625rem)`) so long labels
  ("COMP THRESH") never collide at 1× scale
- One amber accent; no fine-print tag line — nameplate carries name + version only
