# UI Specification v1 — ChameleonProcessor

Generated from `v1-ui-map.json` (the contract — this file is human-readable reference).

## Layout

- **Window / plate:** 60 × 16 cells = 960 × 256 px @ 16 px cells — a wide one-rack-unit strip
- **Mode:** `scalable` — resizable, aspect-locked (4:1.07), corner gripper, scale range 0.5–3.0, letterbox fill `--surface`
- **Sections** (left → right, signal flow):
  1. **mast** (full width, top) — nameplate band: "CHAMELEON PROCESSOR"
  2. **BASS** — Gain, Soft/Tight, Comp Thresh
  3. **MID-HI** — Tune, Process
  4. **LC-EQ** — Freq, Intensity
  5. **STEREO** — Width
  6. **OUT** — Bypass switch, IN / OUT level LED meters
- **Fine print** silkscreen line at the bottom of the faceplate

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

## Canvases

| ID | Kind | Position | Production element |
|----|------|----------|-------------------|
| `meter_in` | meter | OUT section, left | `apc-viz` meter, `data-meter="in"` — vertical amber LED bar, red clip lamp |
| `meter_out` | meter | OUT section, right | `apc-viz` meter, `data-meter="out"` — vertical amber LED bar, red clip lamp |

## Color Palette

- Background (plate): `#141414` — matte black faceplate
- Panels (plate-2): `#1c1c1c` · control bodies (plate-3): `#242424`
- Text (ink): `#f2f2f2` white silkscreen · labels `#d0d0d0` · micro `#9a9a9a`
- Accent (amber): `#ffb000` — value arcs, active states, LED bars
- Clip / danger: `#e0482d`

## Style Notes

- Vintage hardware: black faceplate, white silkscreen captions, chunky rounded knobs
- One amber accent only — no multicolor decoration; meters use amber → red (clip)
- Section panels are quiet: 1px `#2c2c2c` rules, no heavy chrome
- Typography: Inter, uppercase, letterspaced captions (see style guide)
