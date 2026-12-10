# Smart Events — GUI Design Plan

## 1. Visual Direction & Productive / Expressive Split
- **Primary Language:** **Direction A — Windows 11 / Fluent 2** (calm, layered tonal surfaces, crisp 1px hairline borders, monoline 1.5px SVG iconography, Windows 11 motion timing), paired with **Linear's quiet chrome & density** and **IBM Carbon's productive/expressive split**.
- **Subject-Grounded Concept ("Stagelight & Seating"):** Warm-neutral slate surfaces (`245°` base hue, low chroma) let event content lead; a single **Indigo-Violet Stagelight Accent (`258°`)** marks the primary action, active navigation indicator, and selected state. Status hues (`Open` emerald `155°`, `Almost Full` amber `72°`, `Full`/destructive crimson `25°`) are lightness-matched in OKLCH.
- **Mode Split:**
  - *Productive (default):* Fast, quiet, dense tables, filters, inspector forms, and toggles.
  - *Expressive (budgeted moments):* Empty-state spot illustrations, the primary CTA, and booking confirmation (animated seat meter fill + undo toast). Never loops; disabled by Reduce Motion.
- **High Contrast Fallback:** Light HC and Dark HC use flat opaque surfaces, high-contrast borders (`>= 3:1`), and plain icon + text in empty states.

## 2. Token System (OKLCH, `scripts/generate_tokens.py` -> `gui/ThemeTokens.inc`)
- **Surfaces:** `app` (canvas/sidebar rail), `panel` (raised cards/dialogs), `well` (sunken Quick Book card), `fill` / `fill-hover` / `fill-active` (interactive steps).
- **Borders:** `border-subtle` (hairline dividers), `border` (controls), `border-strong` (hover), `control` (input outlines `>= 3:1`).
- **Text:** `text` (`>= 7:1`), `text-2` (`>= 4.5:1`), `text-off` (disabled).
- **Semantic:** `accent`, `success`, `warning`, `danger` each with `-bg`, `-border`, `-text`, and solid fill.

## 3. Typography & Data Craft
- **Fonts:** `Inter` / `Segoe UI` for UI; `JetBrains Mono` / `Cascadia Mono` / `Consolas` for IDs, shortcuts, and tabular counters.
- **Type Scale & Weights:** `11px` section/kbd, `12px` caption/label/header, `13px` body, `14px` subheading/brand, `16px` sidebar title, `20px` view/inspector title. Max two weights (`400` Regular, `600` Semibold). Tabular numerals (`tnum`) enabled globally.
- **Dates:** Month-name format everywhere (`1 Apr 2027` in tables, `Thu 1 Apr 2027` in inspector & dropdowns); ISO stored in `SortValue` for chronological sorting and search.

## 4. Spacing, Shape & Motion
- **Grid:** `4px` base (`4, 8, 12, 16, 24, 32, 40`).
- **Radii:** One family: `6px` controls/inputs/rows, `12px` panels/menus/dialogs/toasts, `9999px` pills/switches.
- **Motion (`gui/Motion.h/.cpp`):** `83ms` / `167ms` / `250ms` / `333ms` with decelerate `(0,0,0,1)` entering and accelerate `(1,0,1,1)` leaving. Honors Windows `SPI_GETCLIENTAREAANIMATION` and in-app **Reduce Motion** toggle.
