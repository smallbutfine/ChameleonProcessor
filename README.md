# ChameleonProcessor

**Psychoacoustic Equalizer & Stereo Widener with Analog Character**

A clean, vintage-inspired equalizer and stereo processor built on a parallel
Vitalizer topology — without the tube drive stage. ChameleonProcessor shapes
the low end, demasks the mid-highs, adds controlled top-end sparkle, widens the
stereo image, and blends in gentle analog warmth, all through a resizable
black-face WebView2 UI with real VU meters.

---

## What it does

| Section | Function |
|---|---|
| **BASS** | Soft/tight low-end network with a feed-forward compressor — tames boom or adds body without mud |
| **MID-HI** | Demasking high-pass / all-pass pair — clears midrange clutter and restores clarity |
| **SPARKLE** | High-shelf / peaking EQ — adds air and presence around 4 kHz |
| **STEREO** | Sidechain high-pass / all-pass — widens the stereo image without phase issues |
| **OUTPUT** | Warmth saturation (2× oversampled tanh) + bypass + input/output VU meters |

**Controls:** Bass Gain, Bass Sound (Soft/Tight), Bass Comp Thresh, Mid-Hi Tune, Process Mix, Sparkle Freq, Sparkle Intensity, Stereo Width, Warmth, Bypass

**Metering:** Input and output VU meters with amber safe zone and red clip range

---

## Psychoacoustic design

ChameleonProcessor is built around psychoacoustic principles rather than surgical correction:

- **Bass management:** The soft/tight switch selects between a gentle lowpass and a tighter filter, while the compressor controls dynamic low-end behavior — letting you shape perceived weight without simply boosting or cutting bass
- **Mid-high demasking:** A high-pass / all-pass pair in the mid-high band reduces masking between instruments, improving separation and perceived clarity
- **Sparkle shelf:** A high-shelf with peaking behavior adds perceived air and "expensiveness" in the 2–8 kHz range where human hearing is most sensitive to presence
- **Stereo width:** Sidechain filtering widens the stereo image by decorrelating the side channel, creating a wider soundstage without collapsing to mono
- **Analog warmth:** 2× oversampled gentle tanh saturation, blended in parallel — adds harmonic content and glue without harsh digital clipping

---

## Technical details

- **Formats:** VST3, AU, Standalone (CLAP opt-in)
- **Platform:** Windows (WebView2 UI), macOS, Linux (via GitHub Actions)
- **UI:** Resizable WebView2 interface, vintage black faceplate with white silkscreen and amber accents, aspect-locked scaling (0.5×–3.0×)
- **Architecture:** Parallel processing topology — each band processes independently and mixes at the output, avoiding serial phase accumulation
- **Oversampling:** 2× polyphase IIR oversampling on the warmth stage for alias-free saturation
- **Parameter smoothing:** Anti-zipper smoothing on all controls
- **Presets:** 17 factory presets (Acoustic Guitar, Bass Instrument, Drum Bus Punch, Init, Mastering Glue, Mix Bus Open, Piano, Synth Width, Vocal Presence, plus WIP variations)

---

## Project structure

```
ChameleonProcessor/
├── Source/
│   ├── PluginProcessor.cpp / .h   — DSP engine and parameter layout
│   ├── PluginEditor.cpp / .h      — WebView2 editor and UI relay
│   ├── ParameterIDs.hpp           — Parameter ID definitions
│   └── ui/public/                 — Embedded WebView UI (HTML/CSS/JS)
│       ├── index.html             — Main plugin UI
│       ├── preset-browser.html    — Floating preset browser window
│       └── apc-ui/                — UI kit (CSS, JS, fonts)
├── Design/
│   ├── v1–v4-*                    — Design iterations (ui-map, spec, style guide, test HTML)
│   └── apc-ui/                    — UI kit preview assets
├── Assets/
│   └── presets/
│       ├── Factory/               — 9 factory presets
│       └── _wip/                  — Work-in-progress presets
├── .ideas/
│   ├── creative-brief.md
│   ├── parameter-spec.md
│   ├── architecture.md
│   └── plan.md
├── Tests/
│   └── audio-baseline/            — Test audio files
├── common/
│   └── apc/                       — Vendored APC framework headers
│       ├── juce/                  — ApcWebBridge, ApcPresetStore, etc.
│       └── ApcLicense, ApcSettingsStore, etc.
├── _tools/JUCE/                   — JUCE framework (git submodule)
├── scripts/installer/             — Inno Setup Windows installer
├── CMakeLists.txt                 — Standalone build
├── LICENSE                        — AGPLv3
└── status.json                    — Project state
```

---

## License

**GNU Affero General Public License v3.0**

Copyright (C) 2026 Martin Haverland

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.

This plugin links against the JUCE Framework, which is dual-licensed
under the GNU Affero General Public License v3.0 and a commercial
licence.  This plugin is distributed under the AGPLv3.  If you wish to
use this plugin under different terms (including a proprietary licence),
please contact the copyright holder.

---

## Credits

- **Plugin:** ChameleonProcessor
- **Author:** Martin Haverland
- **Framework:** JUCE 9
- **UI framework:** WebView2 with APC UI kit
- **Inspiration:** Vitalizer-style parallel processing, minus the tube drive

---

## Changelog

See `CHANGELOG.md` for release history.
