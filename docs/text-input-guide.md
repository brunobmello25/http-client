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
   glyph render ....... builds stb_truetype atlas, draws glyph quads
   clay renderer ...... handles CLAY_RENDER_COMMAND_TYPE_CUSTOM
```

The only platform-specific *interface* is font metric callbacks; the layout
logic that consumes them is portable.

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

The exact shape is an open question below.

---

## Roadmap (incremental milestones)

Do these in order; each should run and be understood before moving on.

1. **Static text via a custom element.** Replace `CLAY_TEXT` in the input with
   a custom element; renderer draws a placeholder rect + the text using an
   stb_truetype atlas. Goal: prove the custom-element path end to end.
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

## Non-goals (explicitly out of scope)

- Bidirectional text, complex script shaping, ligatures.
- IME / composition, CJK input, dead keys.
- Unicode grapheme clusters beyond ASCII (documented limitation).
- Font fallback.

Reconsider only if requirements change; these are the expensive parts.

---

## Open questions

- Exact `TextDrawInfo` payload contents and ownership (frame vs permanent arena).
- Per-tab arena: leaning yes (long-lived, not the frame arena; atlas global) —
  not finalized.
- Font metric interface shape (callbacks on a struct vs functions linked in).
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
