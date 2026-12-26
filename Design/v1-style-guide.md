# Style Guide v1 — ChameleonProcessor

**Vibe:** late-80s German studio unit — matte black faceplate, white silkscreen
captions, one amber accent. Never left the mastering rack.

## Color Palette

| Token | Hex | Use |
|-------|-----|-----|
| `--surface` / letterbox | `#0a0a0a` | outside the plate |
| `--plate` | `#141414` | faceplate background |
| `--plate-2` | `#1c1c1c` | raised panels (sections) |
| `--plate-3` | `#242424` | control bodies |
| `--inset` | `#0e0e0e` | wells, meter tracks |
| `--knob` | `#282828` | knob body gradient end |
| `--rule` | `#8a8a8a` | control borders (≥3:1 on plate) |
| `--rule-2` | `#2c2c2c` | quiet dividers, section borders |
| `--ink` | `#f2f2f2` | primary text, pointers, values |
| `--ink-2` | `#d0d0d0` | labels, secondary text |
| `--ink-3` | `#9a9a9a` | micro labels, fine print, units |
| `--accent` | `#ffb000` | THE amber: value arcs, active, LEDs |
| `--accent-text` | `#ffc44d` | amber text (≥4.5:1 on plate) |
| `--accent-ink` | `#1a1200` | text on amber fills |
| `--apc-danger` | `#e0482d` | clip lamp, errors |
| `--led-on` / `--meter-ok` | `#ffb000` | lit LEDs, meter body |
| `--meter-warn` | `#ff7a1a` | meter approach zone |
| `--meter-clip` | `#e0482d` | meter clip zone |

## Typography

- **Font:** Inter (`--font-ui`), fallback `system-ui, sans-serif`
- **Captions:** uppercase, 600 weight, letter-spacing `.12em`, `--ink-2`
- **Micro / fine print:** `--ink-3` (section tags, units, footer line)
- **Values:** `--ink`; amber `--accent-text` only for accent-colored readouts

## Spacing & Geometry

- Grid: 16 px cells; all cells snap to 0.25
- Section panels: 1px `--rule-2` border, radius `--r-panel`, `--plate-2` fill
- Knobs: 4 × 5.5 cells (64 × 88 px @1×) — chunky dial, label above, value below
- Gaps: ≥0.5 cell between controls; ≥1 cell section padding
- Hairlines only — no drop shadows except the knob's subtle `--sh-knob`

## Control Styles

- **Knob:** circular dial, `plate-2 → knob` gradient, 1px `--rule` border,
  white pointer line; value arc in amber when active/hover
- **Bypass (psw):** toggle switch with sliding thumb; ON = amber thumb + amber LED
- **Meters:** vertical LED bars — amber segments, `--meter-warn` approach,
  red clip lamp latches until clicked (kit meter behavior)

## States

- Hover: control border lifts to `--ink-2`; knob border to `--ink-2`
- Active/drag: amber `--accent` border, amber value arc
- Disabled: 40% opacity (kit default)
- Focus: amber focus ring (`--apc-focus = --accent`)

## Example State Description

*Bypass off, bass path working:* faceplate black, all captions white; GAIN knob shows
a thin amber arc at 40%; IN meter flickers amber with the input, OUT meter follows;
clip lamps dark. Toggle BYPASS: thumb slides right, LED lights amber, meters freeze.
