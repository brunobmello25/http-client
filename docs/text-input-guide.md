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
  SDL-coupled platform code that has no agnostic interface — the Clay SDL
  renderer and glyph rasterization — must **not** expose an `os/` header; it
  belongs in its own platform module (planned `src/render/`).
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
| Kerning | **Deferred** (optional polish). |
| Platform renderer | **We own the Clay SDL renderer** (moved out of `lib/clay` into a platform module). No renderer-callback indirection. |
| Glyph atlas format | **RGBA, RGB=255 + A=coverage.** Tint at draw time via `SDL_SetTextureColorMod`; `SDL_SCALEMODE_NEAREST`; `SDL_BLENDMODE_BLEND`. |
| Portable/platform seam | Portable `TextDrawInfo` (`src/text/text_draw.h`, no SDL) passed through Clay `customData`; the platform renderer consumes it. |
| Custom-element sizing | With no `CLAY_TEXT` child, `CLAY_SIZING_FIT` collapses to 0; the editor element needs an **explicit size** (fixed for milestone 1, measured from advances in milestone 2). |

---

## Architecture

```
 app / ui  (portable)
   editing model ...... buffer, caret, anchor, keys, undo, clipboard
   text layout ........ wrapping, advances, caret rect, hit test
   input component .... builds a Clay custom element, supplies draw info
        |
        |  TextDrawInfo (layout + buffer + caret + selection + colors)
        v
 platform (SDL only)
   render/ ............ owns the Clay command loop, incl.
                        CLAY_RENDER_COMMAND_TYPE_CUSTOM
   glyph render ....... stb_truetype atlas + glyph quads (same module)
```

Portable layout consumes font metrics; with the renderer owned by the platform,
those are direct calls rather than a callback struct (see open questions).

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

The layout needs only a few things from the platform. Keep this the *only*
platform-coupled surface:

```c
// owned by platform, used by portable layout
f32  glyph_advance(i32 codepoint, f32 size);
f32  kern(i32 a, i32 b, f32 size);
f32  line_height(f32 size);
f32  ascent(f32 size);
void draw_glyph(i32 codepoint, f32 size, f32 x, f32 y, Color c); // platform
```

The exact shape is an open question below. With the Clay SDL renderer owned by
the platform, the portable-layout ↔ platform seam is leaning toward **direct
calls into the platform module** rather than a callback struct; revisit only if
layout must run without SDL.

---

## Roadmap (incremental milestones)

Do these in order; each should run and be understood before moving on.

1. **Static text via a custom element.** Replace `CLAY_TEXT` in the input with
   a custom element; the renderer draws a placeholder rect + the text using an
   stb_truetype atlas. Goal: prove the custom-element path end to end.
   Sub-steps:
   - (a) portable element carries a `TextDrawInfo` payload; confirm the
     `CUSTOM` command reaches the renderer (prototyped, then reverted).
   - (b) platform renderer draws a placeholder rect from the command's
     `boundingBox` (prototyped, then reverted).
   - (c) load the font bytes and build the stb_truetype atlas (RGBA,
     white + coverage).
   - (d) draw glyph quads with a pen/advance loop.
   Note: the custom element must be given an **explicit size** — with no
   `CLAY_TEXT` child, `CLAY_SIZING_FIT` collapses to zero.
2. **Real advances + box sizing.** Measure the buffer with stb_truetype
   advances, compute line height, size the Clay element from it.
3. **Caret from layout.** Cache prefix x offsets; draw a 1px caret at the
   caret offset. Blink optionally.
4. **Keyboard editing model.** Insert/delete at caret, left/right/home/end,
   caret + anchor updates. No selection highlight yet.
5. **Hit testing + selection.** Mouse down/drag → caret; highlight selection
   rects; shift+arrows.
6. **Multiline + wrapping.** Greedy wrap to width; up/down navigation; per-line
   caret/hit-testing.
7. **Scrolling + clipping.** Keep caret visible; Clay clip element.
8. **Polish.** Clipboard (copy/cut/paste), undo/redo, ctrl+arrows, delete word,
   select word/all, double-click.

---

## Implementation gotchas (stb_truetype / SDL)

- Define `STB_TRUETYPE_IMPLEMENTATION` in **exactly one** platform file, before
  including `stb_truetype.h`. Its implementation block sits *outside* the
  header guard, so include order is what matters.
- `stbtt_fontinfo` stores a pointer into the font bytes and dereferences it
  during rasterization, so the font buffer must outlive the atlas (don't free
  it after `stbtt_InitFont`).
- `space` (and other blank glyphs) rasterize to a 0×0 bitmap but still have a
  real advance — count the advance, skip the blit.
- Glyph placement: `xoff/yoff` are relative to the pen position and baseline,
  with **y increasing downward**; the top-left of a glyph's bitmap lands at
  `(pen_x + xoff, baseline_y + yoff)`, and the baseline sits `ascent` below the
  top of the line box.
- `app.so` must never see SDL or stb includes — keep all of the above in the
  platform module and pass only plain data (`TextDrawInfo`) across the seam.

---

## Non-goals (explicitly out of scope)

- Bidirectional text, complex script shaping, ligatures.
- IME / composition, CJK input, dead keys.
- Unicode grapheme clusters beyond ASCII (documented limitation).
- Font fallback.

Reconsider only if requirements change; these are the expensive parts.

---

## Open questions

- Exact `TextDrawInfo` payload contents (currently `{text, length, font_size,
  color}`) and ownership. Leaning **frame arena**, since it's consumed within
  the same frame.
- Per-tab arena: leaning yes (long-lived, not the frame arena; atlas global) —
  not finalized.
- Font metric interface shape: leaning **direct platform calls** now that we
  own the renderer, rather than callbacks on a struct.
- Atlas dimensions and shelf-packing details (fixed 256×256 to start?).
- Kerning in v1 or later (leaning later).
- Per-line custom elements: revisit only if a feature needs it.

---

## Glossary

- **Buffer**: the bytes being edited.
- **Custom element**: Clay element that delegates drawing to the renderer.
- **Advance / Kerning / Ascent / Descent**: font layout quantities.
- **Glyph atlas**: texture cache of rasterized glyphs.
- **Anchor / Caret**: selection origin and active selection end.
- **Hit test**: mapping a screen point to a text offset.
