# Style Guide v4 — ChameleonProcessor

**Vibe:** late-80s German studio unit — matte black faceplate, white silkscreen
captions, one amber accent, wide VU dials. Never left the mastering rack.

Changes from v3: LC-EQ panel renamed SPARKLE, OUT renamed OUTPUT; VU dial brand
caption removed (now opt-in via `--vu-brand`).

## Color Palette

| Token | Hex | Use |
|-------|-----|-----|
| `--surface` / letterbox | `#0a0a0a` | outside the plate |
| `--plate` | `#141414` | faceplate background |
| `--plate-2` | `#1c1c1c` | raised panels (sections) |
| `--plate-3` | `#242424` | control bodies |
| `--inset` | `#0e0e0e` | wells, tracks |
| `--knob` | `#282828` | knob body gradient end |
| `--rule` | `#8a8a8a` | control borders (≥3:1 on plate) |
| `--rule-2` | `#2c2c2c` | quiet dividers, section borders |
| `--ink` | `#f2f2f2` | primary text, pointers, VU markings |
| `--ink-2` | `#d0d0d0` | labels, secondary text |
| `--ink-3` | `#9a9a9a` | micro labels, version string |
| `--accent` | `#ffb000` | THE amber: value arcs, active, VU safe zone |
| `--accent-text` | `#ffc44d` | amber text (≥4.5:1 on plate) |
| `--accent-ink` | `#1a1200` | text on amber fills |
| `--apc-danger` | `#e0482d` | clip lamp, errors |
| `--day-meter-face` | `#0e0e0e` | VU dial face (dark, keeps white markings legible) |
| `--meter-clip` | `#e0482d` | VU clip zone / lamp |
| `--t-label` | `max(9px, .5625rem)` | control caption size (overlap-safe at 1×) |
| `--vu-brand` | *(unset)* | optional brand caption on VU dials — deliberately not set |

## Typography

- **Font:** Inter (`--font-ui`), fallback `system-ui, sans-serif`
- **Captions:** uppercase, 600 weight, letter-spacing `.12em`, `--ink-2`, 9px floor
- **Micro:** `--ink-3` (section tags, version number, units)
- **Values:** `--ink`; amber `--accent-text` for accent-colored readouts

## Spacing & Geometry

- Grid: 16 px cells; all cells snap to 0.25
- Section panels: 1px `--rule-2` border, radius `--r-panel`, `--plate-2` fill
- Knobs: 3.5 × 5 cells (56 × 80 px @1×) — compact dial, label + value, ≥1.25-cell gaps
- VU meters: 6.75 × 3.75 cells (108 × 60 px @1×) each, landscape, side by side in OUTPUT
- Hairlines only — no drop shadows except the knob's subtle `--sh-knob`

## Control Styles

- **Knob:** circular dial, `plate-2 → knob` gradient, 1px `--rule` border,
  white pointer line; amber value arc when active/hover
- **Bypass (psw):** toggle switch, sliding thumb; ON = amber thumb + amber LED
- **VU meters:** dark dial face (`--day-meter-face`), white hairline arc + ticks +
  needle, amber safe-zone arc, red clip dot, glass glare, no brand caption;
  production needles drawn by plugin JS with live levels

## States

- Hover: control border lifts to `--ink-2`
- Active/drag: amber `--accent` border, amber value arc
- Disabled: 40% opacity (kit default)
- Focus: amber focus ring (`--apc-focus = --accent`)

## Example State Description

*Bypass off, program running:* black faceplate, white captions; GAIN shows a thin
amber arc at 40%; both VU needles sway with the program across the wide dark dials,
amber safe-zone arcs lit; clip dots dark. Toggle BYPASS: thumb slides right, LED
lights amber, needles settle.
