# Text Input — Implementation Guide

This document guides the incremental, from-scratch implementation of a
fully-featured text input component. It is the standing brief for AI
assistants working on this feature.

---

## Working agreement (read this first)

This project is a learning exercise. The author wants to *understand* every
piece, not receive finished files to paste. Therefore an AI assistant must:

- **Never dump whole files or large code blocks to copy-paste.** Produce code
  only in small, explained increments, and only after the author asks.
- **Explain the concept before the code.** For each step, say what problem is
  being solved, what the data looks like, and why this approach was chosen.
- **Propose the next small step, then wait.** Do not implement ahead of the
  author. Ask "want to do X next?" rather than producing X.
- **Prefer questions over assumptions.** When a design fork appears, present
  the tradeoff and let the author decide.
- **Keep this document up to date** when a decision changes.
- Optimization discussion comes only after the naive version works.
- **Batch tightly-coupled increments.** Don't insert throwaway verification
  steps between steps that only make sense together (e.g. build the atlas, then
  immediately draw with it).

If the author asks "how", answer the question and stop. Do not treat it as
"write this for me."

---

## Project context

- Application code (everything under `src`, from `app.c` outward) is intended
  to be **platform agnostic**.
- The single allowed platform-coupled dependency is **Clay**, used only as a
  lightweight layout library, and it is planned to be replaced with a custom
  layout solution eventually.
- The platform layer is `src/main.c` plus `src/os/*` (e.g. `os_core_linux.c`).
  Only this layer may touch SDL / OS APIs.
- `src/os/*.h` are **agnostic boundaries** (`os_core.h` includes only
  `base_core.h`), implemented by platform files like `os_core_linux.c`.
- The font module follows that same shape, colocated in `src/renderer/`:
  `render_font.h` is the **agnostic boundary** (no SDL; declares
  `font_atlas_init` and the metric queries) and `render_font_sdl3.{h,c}` is the
  platform implementation (SDL + stb). `app.so` includes only `render_font.h`.
- SDL-coupled platform code with no agnostic interface — the Clay SDL renderer
  and glyph rasterization — lives in `src/renderer/` (`clay_renderer_sdl3.h`).
- Hot reload: `app.c` is compiled into `app.so` **without SDL include paths or
  SDL libraries** (`build.sh`). Any SDL/TTF code must live in the platform
  layer, never in `app.so`.

---

## Goal

A single-line-starting, eventually **multiline** text input:

- Own editing model (buffer, caret, selection, key handling, clipboard, undo).
- Own text layout (line wrapping, glyph advances, caret geometry, hit testing).
- Own glyph rendering (rasterization + drawing).
- Clay provides only the surrounding box: background, border, padding,
  position, clipping/scroll, hover/focus, z-order.

The editor must not depend on `SDL_ttf` for layout or rendering.

---

## Locked decisions

| Decision | Choice |
|---|---|
| Text coverage | **Latin / ASCII only.** No bidi, no complex shaping, no IME/CJK. |
| Editing model | Owned by us; new `text/` module. |
| Text layout | Owned by us, platform agnostic. |
| Glyph rendering | Owned by us, via a Clay **custom element**. |
| Custom element granularity | **One per whole editor.** Revisit per-line only if a feature needs it. |
| Font metrics + rasterization | **stb_truetype** (single header). |
| SDL_ttf | Not used in the editor path. |
| Indexing | Text offsets are **byte offsets** (ASCII == char offset here). |
| Caret/selection model | `anchor` + `caret` byte offsets; caret is the active end. |
| Buffer storage | Growable `String`. |
| Per-tab memory | Leaning yes: tab-lifetime arena; atlas stays global. Not finalized. |
| Pen placement | Integer `pen_x`; advance by `round(advance)` per glyph; baseline rounded once. Mirrors SDL_ttf/FreeType integer positioning, so spacing matches the SDL_ttf path. |
| Kerning | **Deferred** (optional polish). Current font has no legacy `kern` table (GPOS only), so stb cannot apply it — see open questions. |
| Platform renderer | **Done:** Clay SDL renderer moved out of `lib/clay` into `src/renderer/clay_renderer_sdl3.h` (only `clay.h` stays in `lib/clay`). No renderer-callback indirection. |
| Glyph atlas format | **RGBA, RGB=255 + A=coverage.** Tint at draw time via `SDL_SetTextureColorMod`; `SDL_SCALEMODE_NEAREST`; `SDL_BLENDMODE_BLEND`. |
| Portable/platform seam | Portable `TextDrawInfo` (`src/text/text_draw.h`, no SDL, pure data) passed through Clay `customData`; the platform renderer consumes it. |
| Metric seam | Portable code calls `text_measure_width` / `text_line_height` **directly** through the agnostic `render_font.h`; the linker resolves them against the main unit via `-rdynamic` (same mechanism as Clay). No callback struct. |
| Input seam | Portable `App_Input` (`App_Key keys[]` + `String text` + `u32 mods`) in `app.h`, built in `main.c` from SDL events. **One frame's worth** of input, zeroed once per frame *before* polling — not a queue, no linked list. Lives on `AppState` for now (a by-value local param was the alternative). |
| Custom-element sizing | With no `CLAY_TEXT` child, `CLAY_SIZING_FIT` collapses to 0; the editor element needs an **explicit size** — **done:** measured from stb advances in milestone 2. |
| Font byte loading | `OS_ReadEntireFile(arena, path) -> OS_File{bytes, size}` in the OS layer (`os_core.h`); read into `permanent_arena` so the bytes outlive the atlas. |
| Atlas module | `src/renderer/render_font_sdl3.{h,c}` (platform) behind the agnostic boundary `src/renderer/render_font.h`; file-static **global** atlas; lazy single-size build keyed off the requested `font_size`. |
| Atlas packing | Fixed 256×256, shelf packing; printable ASCII 32..126, indexed by byte value. |

---

## Architecture

```
 app / ui  (portable)
   editing model ...... buffer, caret, anchor, keys, undo, clipboard
   text layout ........ wrapping, advances, caret rect, hit test
   input component .... builds a Clay custom element, supplies draw info
        |
        |  TextDrawInfo (via Clay customData)  +  direct metric calls
        v
 platform (SDL only)
   renderer/
     render_font.h ........... agnostic boundary (no SDL): init + metrics
     render_font_sdl3.{h,c} .. stb atlas (lazy) + glyph drawing
     clay_renderer_sdl3.h .... owns the Clay command loop,
                               incl. CLAY_RENDER_COMMAND_TYPE_CUSTOM
   os/ ..................... OS_ReadEntireFile (reads the font bytes)
```

Portable code consumes font metrics through the direct calls declared in the
agnostic `render_font.h` and defined in the platform `render_font_sdl3.c`; the
dynamic linker resolves them from the main unit at `dlopen` (`-rdynamic`). Pure
data (`TextDrawInfo`, `src/text/text_draw.h`, no SDL) rides through Clay
`customData`.

---

## Core concepts (refresher)

- **Advance**: horizontal distance the pen moves after drawing a glyph. Sum of
  advances = string width. Kerning adjusts between specific pairs; optional for
  v1 but needed for pixel-perfect proportional text.
- **Kerning**: per-pair spacing correction (e.g. `AV`, `To`). By raw advances
  those pairs look too far apart, so fonts specify a negative adjustment.
  Because we own both layout and rendering, skipping it causes **no drift** —
  caret and glyphs still agree. Purely visual polish; deferred.
  `stbtt_GetCodepointKernAdvance(font, a, b)` exposes it later.
- **Font metrics**: ascent, descent, line gap → line height. Needed to size the
  box and place baselines.
- **Glyph atlas**: rasterize glyphs once into a texture keyed by codepoint+size;
  rendering becomes textured-quad blits. Built in the platform layer, and kept
  **global/platform-owned**, not per tab.
- **Clay custom element**: `Clay_CustomElementConfig.customData` passes a
  pointer through layout; Clay emits `CLAY_RENDER_COMMAND_TYPE_CUSTOM` with a
  bounding box. The renderer's custom case draws the editor contents. This is
  the sanctioned escape hatch — we keep Clay's box/clip/z-order and take over
  only the glyph layer.
- **Custom element mechanics**: Clay copies `custom.customData` verbatim into
  the `CUSTOM` command's `renderData.custom.customData`. `backgroundColor` is
  passed *through* to that command (no separate `RECTANGLE`), so the custom case
  owns drawing the box. `customData` must be non-null to emit the command, and
  its pointee must outlive layout — allocate it in the frame arena, never on the
  stack of the component function.
- **Custom element granularity**: a custom element is one unit of drawing with
  one bounding box. "Whole editor" = one Clay element sized to the full text;
  the draw routine loops over all lines/selection/caret inside it. "Per line" =
  a vertical stack of elements, one per wrapped line, so Clay manages line
  geometry. For v1 we use **one per whole editor**; per-line only pays off for
  variable line heights, per-line backgrounds/gutters, or line-level scrolling.
- **Line wrapping**: greedy break on spaces to a max width; each line records
  its byte range and per-glyph x offsets.
- **Caret vs selection**: `anchor` is where selection began, `caret` is the
  active end. Collapsed when equal. Selection = normalized `[min, max)`.
- **Hit testing**: point → byte offset, by locating the line from y, then
  binary-searching cached x positions; snap to the nearer boundary.
- **Coordinate spaces**: layout works in text-local space (origin at text top
  left); the renderer adds the custom element's box origin.

---

## Font metrics interface (portable boundary)

The layout needs only a few things from the platform. This is the *only*
platform-coupled surface: declared in the SDL-free `src/renderer/render_font.h`
and defined in the platform `src/renderer/render_font_sdl3.c` (colocated, the
`os_core.h` / `os_core_linux.c` shape).

```c
void font_atlas_init(Arena *arena, OS_File font_bytes);          // startup
i32  text_measure_width(const char *s, i32 len, i32 font_size);  // prefix-advance sum
i32  text_line_height(i32 font_size);                            // ascent-descent+gap
```

Call shape: portable code includes `render_font.h` and calls these directly.
`main` is linked `-rdynamic` (`build.sh`), so `dlopen` resolves the undefined
symbols in `app.so` against definitions compiled into the main unit — no
callback struct, no renderer indirection. Revisit only if layout must run
without SDL.

- Both metric functions call `font_atlas_set_size(font_size)` internally, so
  they are correct even when invoked during layout, before any draw.
- `text_measure_width` sums `(i32)roundf(glyph.advance)` per byte and skips
  non-printable bytes **without advancing** — byte-for-byte identical to the
  draw pen loop, so measurement and rendering cannot drift.
- The earlier sketch's `kern` / `ascent` / `draw_glyph` are not exposed:
  `ascent` is used platform-side by `font_atlas_draw`, kerning is deferred, and
  glyph drawing stays inside the custom-element routine.

---

## Roadmap (incremental milestones)

Do these in order; each should run and be understood before moving on.

1. **Static text via a custom element.** Replace `CLAY_TEXT` in the input with
   a custom element; the renderer draws the text using an stb_truetype atlas.
   Goal: prove the custom-element path end to end.
   Sub-steps:
   - (a) **[done]** portable element carries a `TextDrawInfo` payload; the
     `CUSTOM` command reaches the renderer (`ui_components.c`,
     `clay_renderer_sdl3.h`).
   - (b) **[done]** platform renderer draws from the command's `boundingBox`
     (the magenta placeholder; now replaced).
   - (c) **[done]** font bytes loaded via `OS_ReadEntireFile`; stb_truetype
     atlas built (RGBA, RGB=255 + A=coverage), shelf-packed 256×256.
   - (d) **[done]** draw glyph quads with a pen/advance loop: integer `pen_x`,
     `draw_x = pen_x + glyph->xoff`, `baseline_y` rounded once, and
     `pen_x += round(advance)` per glyph (mirrors SDL_ttf's per-glyph integer
     rounding). Blank glyphs advance without a blit.
   Note: the custom element must be given an **explicit size** — with no
   `CLAY_TEXT` child, `CLAY_SIZING_FIT` collapses to zero.
2. **Real advances + box sizing. [done]** `text_measure_width` /
   `text_line_height` measure the buffer with stb advances; `ui_components.c`
   sizes the Clay element to the measured width and line height
   (`CLAY_SIZING_FIXED`) instead of `GROW`.
3. **Caret from layout. [done — increment 3a, solid caret]** Draw a 1px caret
   at a caret byte offset.
   - `Text_DrawInfo` gained `i32 caret` (`-1` = hidden); the caret reuses
     `color` for now (`caret_color` remains an open question).
   - the caret offset is sourced from the input component (temporary:
     hardcoded in `ui_components.c`; real editing state arrives in
     milestone 4).
   - `font_atlas_draw` captures `pen_x` when `byte_index == caret` — the
     capture sits *above* the non-printable `continue`, so a caret on a
     skipped byte still lands — falls back to the final `pen_x` when
     `caret >= length`, sets the render draw color from `info->color`, and
     `SDL_RenderFillRect`s a `1 × text_line_height(font_size)` rect at that x.
     (Use `SDL_SetRenderDrawColor` — the caret fill ignores the glyph
     texture's color mod — and `SDL_RenderFillRect`, not `SDL_RenderRect`,
     which outlines and yields a ~2px caret.)
   Deferred: blinking (needs a timer); the cached prefix-x array (pays off at
   milestone 5/6).
4. **Keyboard editing model (in progress).** Insert/delete at caret,
   left/right/home/end, caret + anchor updates. No selection highlight yet.
   Sub-steps:
   - (a) **[partial]** input seam. Portable `App_Input` (`App_Key` enum +
     `String text` + `App_Key keys[]` + `u32 mods`) lives in `app.h` on
     `AppState`; `main.c` zeroes it once per frame before `SDL_PollEvent`,
     maps `SDL_EVENT_KEY_DOWN` through `map_sdl_key` (only the six action keys;
     letters fall through to text input), and copies `SDL_EVENT_TEXT_INPUT`
     bytes into `input.text` (frame arena). `app.c` now passes
     `.buffer = s->input.text` into `TextInput`. **Remaining:** the caret is
     still hardcoded `2` in `ui_components.c`; there is no `caret` / `anchor` /
     `TextEdit` state, and nothing consumes `input.keys`, so typing still has no
     editing effect.
   - (b) apply the frame's `input.keys` as pure `TextEdit` operations
     (insert/backspace/delete/move) in `app_update_and_render`, before layout.
5. **Hit testing + selection.** Mouse down/drag → caret; highlight selection
   rects; shift+arrows.
6. **Multiline + wrapping.** Greedy wrap to width; up/down navigation; per-line
   caret/hit-testing.
7. **Scrolling + clipping.** Keep caret visible; Clay clip element.
8. **Polish.** Clipboard (copy/cut/paste), undo/redo, ctrl+arrows, delete word,
   select word/all, double-click.

---

## Status snapshot

- Milestones 1 and 2 are complete. The input measures its buffer with stb
  advances and sizes its Clay element to the measured text (`ui_components.c`).
- Font module (Option A layout): `src/renderer/render_font.h` is the SDL-free
  **agnostic boundary**; `src/renderer/render_font_sdl3.{h,c}` is the platform
  implementation (colocated, `_sdl3`-suffixed). `render_font.h` declares
  `font_atlas_init`, `text_measure_width`, `text_line_height`; the two metric
  queries call `font_atlas_set_size` internally and mirror the draw pen loop.
- `Text_DrawInfo` lives in `src/text/text_draw.h` (pure data, no SDL) and rides
  through Clay `customData`. The dead `ui_text.h` / `ui_text_sdl.c` (unused
  SDL_ttf backend stub) were deleted.
- `FontAtlas` is a file-static global in `render_font_sdl3.c`: `stbtt_InitFont`
  at startup, then a lazy **single-size** build of a 256×256 RGBA atlas
  (white + coverage, shelf-packed), uploaded once as a `STATIC` `RGBA32`
  texture with `NEAREST` scaling. Metrics (`scale`, `ascent`, `line_height`,
  per-glyph advances) are computed by `font_atlas_set_size` separately from the
  texture, so measurement works before the first draw. `font_atlas_set_size` is
  guarded by a `metrics_px` sentinel and owns the glyph-array `MemoryZero`.
- `font_atlas_draw` draws the buffer with the integer pen/advance loop
  (`pen_x += (i32)roundf(glyph->advance)`).
- Milestone 3a is complete: `Text_DrawInfo.caret` drives a solid caret.
  `font_atlas_draw` captures `pen_x` at `byte_index == caret` (above the
  non-printable skip), falls back to the final `pen_x` for `caret >= length`,
  sets `SDL_SetRenderDrawColor` from `info->color`, and `SDL_RenderFillRect`s a
  `1 × text_line_height` rect. The offset is still a hardcoded placeholder in
  `ui_components.c`; blinking is deferred.
- Milestone 4a is **partially** done — the input seam only. `App_Input
  { String text; App_Key keys[16]; i32 key_count; u32 mods; }` (plus the
  `App_Key` enum) lives in `app.h` on `AppState`. `main.c` zeroes
  `app_state->input` once per frame (before `SDL_PollEvent`), maps
  `SDL_EVENT_KEY_DOWN` via `map_sdl_key` (unmapped keys → `APP_KEY_NONE`,
  dropped), and copies `SDL_EVENT_TEXT_INPUT` bytes into `input.text`
  (frame arena). `app.c` passes `.buffer = s->input.text` into `TextInput`.
  Not yet done: the caret is still hardcoded `2`, there is no
  `caret`/`anchor`/`TextEdit` state, and `input.keys`/`input.mods` have no
  consumer, so typing produces no editing behavior yet.
- `main` is linked `-rdynamic`; `app.so` resolves `text_measure_width` /
  `text_line_height` at `dlopen`, the same way it resolves every `Clay_*` call.

---

## Implementation gotchas (stb_truetype / SDL)

- Define `STB_TRUETYPE_IMPLEMENTATION` in **exactly one** platform file, before
  including `stb_truetype.h`. Its implementation block sits *outside* the
  header guard, so include order is what matters.
- `stbtt_fontinfo` stores a pointer into the font bytes and dereferences it
  during rasterization, so the font buffer must outlive the atlas (don't free
  it after `stbtt_InitFont`).
- `space` (and other blank glyphs) return a **NULL** bitmap with `w==0`,`h==0`
  but still have a real advance — count the advance, skip the blit. Test
  `w <= 0 || h <= 0` (matches stb's `if (gbm.w && gbm.h)` gate).
- `stbtt_GetCodepointBitmap` **allocates** the coverage bitmap and returns the
  pointer; capture it, blit it into the atlas, then `stbtt_FreeBitmap`. Blank
  glyphs return `NULL`, so free only when non-NULL.
- `stbtt_InitFont(info, data, offset)`'s third arg is an **offset** into the
  data (`0`, or `stbtt_GetFontOffsetForIndex(data, 0)`), *not* the buffer
  length.
- `scale_x == 0` is a sentinel meaning "use `scale_y`" — pass `0, scale` for a
  uniform (non-condensed) font.
- The atlas is RGB=255 (white) + A=coverage; color is applied at draw time via
  `SDL_SetTextureColorMod`, which is **persistent texture state**. On
  little-endian, `SDL_PIXELFORMAT_RGBA32` stores alpha at byte `+3` of each
  texel.
- Glyph placement: `xoff/yoff` are relative to the pen position and baseline,
  with **y increasing downward**; the top-left of a glyph's bitmap lands at
  `(pen_x + xoff, baseline_y + yoff)`, and the baseline sits `ascent` below the
  top of the line box.
- Advancing an `i32` pen by a `f32` advance (`pen_x += glyph->advance`)
  truncates the fraction toward zero and never carries it, so the line suffers
  a *cumulative* squish (~0.5px/glyph). Round explicitly each step:
  `pen_x += (i32)roundf(glyph->advance)`. Rounding only at draw time
  (`round(pen_x + xoff)` with a float accumulator) is **not** equivalent — it
  rounds the running sum instead of each increment and lands 1px off on some
  glyphs. SDL_ttf rounds the pen *after each advance* (`SDL_ttf.c:3607-3610`),
  which is why the integer-pen form is the one that matches.
- stb's rasterizer does not low-pass filter coverage the way FreeType's default
  grayscale path does, so stb glyph ink is ~1px lighter/thinner than SDL_ttf at
  the same size even when metrics and inter-glyph spacing match. Placement can
  be matched; per-pixel ink cannot (without adding a coverage filter/gamma).
- Metric/draw agreement: `text_measure_width` and `font_atlas_draw` must use
  the same `(i32)roundf(advance)` step and the same "skip non-printable without
  advancing" rule, or the measured box won't match the glyphs. Both read the
  cached `glyphs[c].advance` filled by `font_atlas_set_size`.
- `font_atlas_set_size` owns the `MemoryZero` of the glyph array (it is the
  authority on when metrics change, gated by `metrics_px`); `font_atlas_build`
  must **not** zero the array separately, or it would wipe the advances a prior
  measurement fill.
- `app.so` must never see SDL or stb includes — it includes only the agnostic
  boundaries (`render_font.h`, `text_draw.h`) and passes plain data
  (`TextDrawInfo`) across the seam.
- `SDL_Event` is a union: `event.text.text` points *inside* the event and is
  overwritten by the next `SDL_PollEvent`. Copy the bytes (as `main.c` does);
  never store the pointer past the event.
- Several `SDL_EVENT_TEXT_INPUT` events can land in one frame. `main.c`
  currently *reassigns* `input.text` per event (`string_alloc` + assign), so a
  second event drops the first character. Accumulate onto the existing
  `input.text` instead — required before 4b inserts anything.
- `SDL_EVENT_KEY_UP` carries no action for this editor; only `KEY_DOWN`
  appends. Auto-repeat re-fires `KEY_DOWN` (`event.key.repeat == true`) and is
  treated as a fresh press, which is what gives hold-to-repeat — and the only
  realistic way to fill `keys[]`.
- The per-frame `App_Input` reset must sit **once per frame, before**
  `SDL_PollEvent`. Putting it inside the poll loop (or never clearing
  `input.text`) leaves a stale/dangling buffer that the per-frame render prints
  forever — the bug 4a fixed.

---

## Non-goals (explicitly out of scope)

- Bidirectional text, complex script shaping, ligatures.
- IME / composition, CJK input, dead keys.
- Unicode grapheme clusters beyond ASCII (documented limitation).
- Font fallback.

Reconsider only if requirements change; these are the expensive parts.

---

## Open questions

- Exact `TextDrawInfo` payload contents and ownership. Currently
  `{text, length, font_size, color}`; milestone 3 adds a caret offset (and
  possibly a separate caret color). Leaning **frame arena**, since it's
  consumed within the same frame.
- Per-tab arena: leaning yes (long-lived, not the frame arena; atlas global) —
  not finalized.
- Font metric interface shape: **resolved** — direct calls declared in the
  agnostic `render_font.h`, defined in `render_font_sdl3.c`, resolved against
  the main unit via `-rdynamic`. No callback struct.
- Caret state ownership (milestones 3/4): 3a used a throwaway hardcoded offset
  in the component; 4a wired the *buffer* end to end but left the caret
  hardcoded `2`. The real state still isn't placed — a field on `AppState` /
  `UI_TextInputParams`, or a `text/` module with
  `TextEdit { String buffer; i32 caret; i32 anchor; }`. Not finalized; leaning
  the `text/` module, since it's where 5/6 (hit testing, wrap) will live.
- `input.text` on `AppState` vs a by-value `App_Input` local passed into
  `app_update_and_render`: 4a chose the `AppState` field. The by-value local
  would make the one-frame lifetime structural (no hand-written per-frame
  zeroing to forget). Revisit if the manual reset causes bugs.
- Caret color: 3a reused `Text_DrawInfo.color`; whether to add a dedicated
  `caret_color` is still open (worth it once selection highlight lands in
  milestone 5).
- Atlas dimensions: **resolved** — fixed 256×256 with shelf packing (see Locked
  decisions). Revisit only if a second font size or a larger glyph set needs it.
- Single-size vs per-size atlas caching: still one size at a time (the atlas is
  rebuilt when `px` changes); milestone 2 only exercised one size, so this
  remains unresolved — reconsider when a second size must coexist.
- Kerning in v1 or later: leaning later, and now effectively blocked for the
  current font — `Quicksand-Semibold.ttf` has **no legacy `kern` table** (GPOS
  only, unitsPerEm 1000), and `stbtt_GetCodepointKernAdvance` reads only `kern`,
  so it returns 0 for every pair. Genuine kerning would need an offline-baked
  GPOS pair table (e.g. the ~96×96 ASCII pair adjustments). FreeType's
  KERNING_MODE_SMART lsb/rsb nudging (`SDL_ttf.c:3442-3462`) is likewise not
  reproducible with stb — accepted limitation.
- Per-line custom elements: revisit only if a feature needs it.

---

## Glossary

- **Buffer**: the bytes being edited.
- **Custom element**: Clay element that delegates drawing to the renderer.
- **Advance / Kerning / Ascent / Descent**: font layout quantities.
- **Glyph atlas**: texture cache of rasterized glyphs.
- **Coverage**: per-pixel ink amount (0..255) produced by rasterization; stored
  in the atlas alpha channel.
- **Shelf packing**: simple rectangle packing that fills a texture row by row,
  wrapping to a new "shelf" below when a glyph doesn't fit the current row.
- **Anchor / Caret**: selection origin and active selection end.
- **Hit test**: mapping a screen point to a text offset.
