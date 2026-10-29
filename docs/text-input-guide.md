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
- **Be terse.** Answer what was asked. No essays, no restating the doc back.
- **Lead with usage.** Show where the code is called before proposing new
  structures or helpers.
- **No speculative infrastructure.** Don't add a function or macro until a
  real call site needs it.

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
  `font.h` is the **portable boundary** (no SDL; holds `TextDrawInfo` and the
  metric queries) and `font_sdl3.{h,c}` is the platform implementation
  (SDL + stb). `app.so` includes only `font.h`.
- SDL-coupled platform code with no portable interface — the Clay SDL renderer
  and glyph rasterization — lives in `src/renderer/` (`clay_renderer_sdl3.h`,
  `font_sdl3.c`).
- Hot reload: `app.c` is compiled into `app.so` **without SDL include paths or
  SDL libraries** (`build.sh`). Any SDL/TTF code must live in the platform
  layer, never in `app.so`.
- Keep the shape small. Every file, header, and struct must earn its place; do
  not add a layer for a concern that does not exist yet.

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
| Editing model | Owned by us. Starts inline in `app.c`; split into a module only when it outgrows the file. |
| Text layout | Owned by us, platform agnostic. |
| Glyph rendering | Owned by us, via a Clay **custom element**. |
| Custom element granularity | **One per whole editor.** Revisit per-line only if a feature needs it. |
| Font metrics + rasterization | **stb_truetype** (single header). |
| SDL_ttf | Not used in the editor path. |
| Indexing | Text offsets are **byte offsets** (ASCII == char offset here). |
| Caret/selection model | `anchor` + `caret` byte offsets; caret is the active end. |
| Buffer storage | Growable `String`. |
| Pen placement | Integer `pen_x`; advance by `round(advance)` per glyph; baseline rounded once. Mirrors SDL_ttf/FreeType integer positioning, so spacing matches the SDL_ttf path. |
| Kerning | **Deferred** (optional polish). Current font has no legacy `kern` table (GPOS only), so stb cannot apply it — see open questions. |
| Platform renderer | **Done:** Clay SDL renderer moved out of `lib/clay` into `src/renderer/clay_renderer_sdl3.h` (only `clay.h` stays in `lib/clay`). No renderer-callback indirection. |
| Glyph atlas format | **RGBA, RGB=255 + A=coverage.** Tint at draw time via `SDL_SetTextureColorMod`; `SDL_SCALEMODE_NEAREST`; `SDL_BLENDMODE_BLEND`. |
| Portable/platform seam | Portable `TextDrawInfo` (`src/renderer/font.h`, no SDL) passed through Clay `customData`; the platform renderer consumes it. |
| Metric seam | Portable code calls `text_measure_width` / `text_line_height` **directly** through `src/renderer/font.h`; the linker resolves them against the main unit via `-rdynamic` (same mechanism as Clay). No callback struct. |
| Input seam | One per-frame **`InputQueue`** in `AppState`: arena-allocated `InputEvent` nodes appended in `main.c`, drained **in order** by `app.c` before layout. One channel, so arrival order survives the frame. |
| Event kinds | `TEXT_INPUT` → **content** (a byte run). `KEY_DOWN` → **intent** (editing keys only). Character keys are ignored on `KEY_DOWN`: inserting from both paths would double every character. |
| Why `KEY_DOWN` alone is not enough | Keycodes carry keys, not characters. Shift/caps, AltGr levels, dead keys and clipboard paste all exist only on the `TEXT_INPUT` path. |
| Queue storage | Nodes pushed from `frame_arena` (`ArenaPush` zeroes, so `next` starts NULL). The header lives **by value** in `AppState` and is zeroed once before `SDL_PollEvent`. The reset is load-bearing — a stale `first` points into recycled arena memory. |
| Text payload | Bytes are **copied** (`PushArray` + `MemoryCopy`) at exact size; no per-event cap and no splitting rule. Never store `event.text.text`. |
| Edit state | `String input_buffer` + `i32 input_caret` on `AppState` (`app.h`), zero-init. **No `anchor` yet** — it arrives with selection (milestone 5). |
| Insert granularity | `string_insert_at` takes **one `char`**; the drain loops an event's bytes. ASCII-only, so a run and a loop are equivalent; revisit if caret math gets duplicated per byte. |
| Custom-element sizing | With no `CLAY_TEXT` child, `CLAY_SIZING_FIT` collapses to 0; the editor element needs an **explicit size** — measured from stb advances. |
| Font byte loading | `OS_ReadEntireFile(arena, path) -> OS_File{bytes, size}` in the OS layer (`os_core.h`); read into `permanent_arena` so the bytes outlive the atlas. |
| Atlas module | `src/renderer/font_sdl3.{h,c}` (platform), behind `font.h`; file-static **global** atlas; one lazy build per requested `font_size`. |
| Atlas packing | Fixed 256×256, shelf packing; printable ASCII 32..126, indexed by byte value. |

---

## Architecture

```
 app / ui  (portable, compiled into app.so)
   app.c .............. UI, TextInput component, edit state (milestone 4)
   font.h ............. TextDrawInfo + text_measure_width / text_line_height
        |
        |  TextDrawInfo (via Clay customData)  +  direct metric calls
        v
 platform (SDL only, compiled into the main unit)
   renderer/
     font_sdl3.h ....... font_init + font_draw (SDL renderer)
     font_sdl3.c ....... stb atlas (lazy) + glyph drawing
     clay_renderer_sdl3.h  owns the Clay command loop,
                           incl. CLAY_RENDER_COMMAND_TYPE_CUSTOM
   os/ ................. OS_ReadEntireFile (reads the font bytes)
```

Portable code consumes font metrics through the direct calls declared in
`font.h` and defined in `font_sdl3.c`; the dynamic linker resolves them from
the main unit at `dlopen` (`-rdynamic`). Pure data (`TextDrawInfo`, also in
`font.h`) rides through Clay `customData`.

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
- **Glyph atlas**: rasterize glyphs once into a texture keyed by codepoint, size
  and color; rendering becomes textured-quad blits. Built in the platform
  layer, and kept **global/platform-owned**, not per tab.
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

## Font interface

The layout needs only the metrics. They are declared in the SDL-free
`src/renderer/font.h` and defined in the platform `src/renderer/font_sdl3.c`
(colocated, the `os_core.h` / `os_core_linux.c` shape).

```c
// portable, src/renderer/font.h
typedef struct {
	const char *text;
	i32 length;
	i32 font_size;
	Clay_Color color;
	i32 caret; // byte offset; -1 hides it
} TextDrawInfo;

i32 text_measure_width(const char *s, i32 len, i32 font_size);
i32 text_line_height(i32 font_size);
i32 text_index_at_point(const char *s, i32 len, i32 font_size, f32 x, f32 y);

// platform only, src/renderer/font_sdl3.h
void font_init(Arena *arena, OS_File font_bytes, SDL_Renderer *renderer);
void font_draw(const TextDrawInfo *info, f32 x, f32 y);
```

Call shape: portable code includes `font.h` and calls the metrics directly.
`main` is linked `-rdynamic` (`build.sh`), so `dlopen` resolves the undefined
symbols in `app.so` against definitions compiled into the main unit — no
callback struct, no renderer indirection.

- `font_init` keeps the `SDL_Renderer`. `font_set_size` computes metrics during
  layout; `font_build_atlas` rasterizes and uploads the texture lazily at draw
  time.
- `text_measure_width` sums `(i32)roundf(glyph.advance)` per byte and skips
  non-printable bytes **without advancing** — byte-for-byte identical to the
  draw pen loop, so measurement and rendering cannot drift.
- `text_index_at_point` is the reverse map: it walks the same pen loop and
  returns the byte whose boundary is nearest, snapping at
  `x < pen_x + advance * 0.5f` (float, because `x` is a fractional mouse
  coordinate; a bare `advance / 2` is integer division promoted to float and
  trips `bugprone-integer-division`). Returns `len` past the end. `x` is
  **text-local** (0 = left edge of the text box), `y` is `UNUSED` until
  multiline. O(n) per call, no cached x array — fine at click rate.
- `font_draw` owns ascent, baseline placement and the caret; none of that leaks
  into the portable header.

---

## Roadmap (incremental milestones)

Do these in order; each should run and be understood before moving on.

1. **Static text via a custom element.** Replace `CLAY_TEXT` in the input with
   a custom element; the renderer draws the text using an stb_truetype atlas.
   Goal: prove the custom-element path end to end.
   Sub-steps:
   - (a) **[done]** portable element carries a `TextDrawInfo` payload; the
     `CUSTOM` command reaches the renderer (`app.c`,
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
   `text_line_height` measure the buffer with stb advances; `app.c`
   sizes the Clay element to the measured width and line height
   (`CLAY_SIZING_FIXED`) instead of `GROW`.
3. **Caret from layout. [done — increment 3a, solid caret]** Draw a 1px caret
   at a caret byte offset.
   - `TextDrawInfo` gained `i32 caret` (`-1` = hidden); the caret reuses
     `color` for now (`caret_color` remains an open question).
   - the caret offset is sourced from the input component (temporary:
     hardcoded in `app.c`; real editing state arrives in milestone 4).
   - `font_draw` captures `pen_x` when `byte_index == caret` — the
     capture sits *above* the non-printable `continue`, so a caret on a
     skipped byte still lands — falls back to the final `pen_x` when
     `caret >= length`, sets the render draw color from `info->color`, and
     `SDL_RenderFillRect`s a `1 × text_line_height(font_size)` rect at that x.
     (Use `SDL_SetRenderDrawColor` — the caret fill uses the draw color, not
     the glyph texture — and `SDL_RenderFillRect`, not `SDL_RenderRect`,
     which outlines and yields a ~2px caret.)
   Deferred: blinking (needs a timer); the cached prefix-x array (pays off at
   milestone 5/6).
4. **Keyboard editing model (in progress).** Insert/delete at caret,
   left/right/home/end. No selection highlight yet.
   - (a) **[done]** input seam: a single per-frame `InputQueue` on `AppState`
     (arena-linked `InputEvent` nodes), filled in `main.c`. `TEXT_INPUT` byte
     runs are copied into `frame_arena`; the header is zeroed once before
     `SDL_PollEvent`.
   - (b) **[done]** edit state (`String input_buffer` + `i32 input_caret` on
     `AppState`, zero-initialised) and the drain in `app.c` **before layout**.
     `string_insert_at` inserts **one char** (the drain loops the event's
     bytes), guarded to `0..length`; `MemoryMove` (memmove) shifts the tail
     right, and `string_remove_at` closes the gap on backspace/delete.
   - (c) **[done]** caret advances with each insert, `TextInput` draws from
     `*caret`, `InputKey` enum + `KEY_DOWN` translation in `main.c` (one switch
     with an `INPUT_KEY_NONE` sentinel — the local must be **initialised** to
     it; an enum's first value is not a default for an automatic variable), and
     `app.c` applies the key intents in the drain.
   - Cleanup still open: `app.h` guards the edit-state fields with
     `#if ENABLE_HACKY` and `build.sh` passes `-DENABLE_HACKY` twice — nothing
     needs the flag now, so delete the guard and both flags. `string_from_cstr`
     also has no caller. The keyboard branch in the drain is six `if`s on
     `e->key`; one `switch` reads better.
5. **Hit testing + selection.** Mouse down/drag → caret; highlight selection
   rects; shift+arrows.
   - (a) **[done]** `text_index_at_point` in `font.h` / `font_sdl3.c`: the
     reverse of the pen loop, text-local `x` → byte offset, snapping to the
     nearer boundary.
   - (b) **next** wire the click. `TextInput` runs *inside* layout, so the
     frame's box does not exist while it runs; do it after `Clay_EndLayout`:
     `Clay_GetElementData(CLAY_ID("input-text")).boundingBox`, subtract its `x`
     from the pointer, assign to `input_caret`. Needs the custom child's
     `CLAY_AUTO_ID` replaced with `CLAY_ID("input-text")`. Gate it on
     `active_tab == UI_TAB_REQUESTS`, or the hidden input takes clicks from
     where it last sat. The caret set there draws one frame later, because
     `TextDrawInfo` snapshots `*caret` during layout.
   - Then drag (press + move, not only press) and `anchor` for selection.
6. **Multiline + wrapping.** Greedy wrap to width; up/down navigation; per-line
   caret/hit-testing.
7. **Scrolling + clipping.** Keep caret visible; Clay clip element.
8. **Polish.** Clipboard (copy/cut/paste), undo/redo, ctrl+arrows, delete word,
   select word/all, double-click.

---

## Multiline: what it will cost

Multiline is milestone 6, but three seams are being fixed **now**, in milestone
5, and each one is single-line by construction:

| Seam | Today | What multiline needs |
|---|---|---|
| `TextDrawInfo` (`font.h`) | `text`, `length`, `font_size`, `color`, `caret` — no width | a **wrap width** (or a pre-wrapped line array) so `font_draw` knows where to break |
| `text_measure_width` / `text_line_height` | one line's width, one line's height | a **wrapped** width (max line width) and a **total height** = `lines * line_height` |
| hit testing (milestone 5) | `text_index_at_point(s, len, px, x, y)` — takes a point, `y` `UNUSED`, 1D | pick the line from `y / line_height`, restrict the pen walk to that line's byte range, and add the inverse offset → `(x, y)` for the caret |

Cheap forward-compatibility, no wrapping implemented now:

- The hit-test query already takes a **point** and ignores `y` until lines
  exist — `i32 line = y / text_line_height(font_size)` is the whole of the
  single-line case, so the signature survives milestone 6 unchanged. An
  `text_index_at_x` would have to be replaced rather than extended.
- Leave `TextDrawInfo` alone until wrapping lands, but expect a `wrap_width`
  field and for `caret` to need a y (or for `font_draw` to recompute it).
- Keep every caller measuring through `text_measure_width` — it becomes
  "wrapped width" with no call-site change.

The caret also stops being one `pen_x`: with wrapping it is `(x, y)`, and
up/down navigation needs "same x on the line above", which is why the per-line
glyph x offsets ("each line records its byte range and per-glyph x offsets")
matter more than they look.

---

## Status snapshot

- Milestones 1–4 are complete: the input measures its buffer with stb advances,
  sizes its Clay custom element to that measurement, draws a solid caret from
  edit state, and keeps a persistent buffer that typed bytes and editing keys
  mutate.
- Font module: `src/renderer/font.h` is the portable boundary
  (`TextDrawInfo`, `text_measure_width`, `text_line_height`,
  `text_index_at_point`); `src/renderer/font_sdl3.{h,c}` is the platform
  implementation (`font_init`, `font_draw`, stb atlas). Measure, draw and hit
  test share one pen loop (`(i32)roundf(advance)`, non-printable bytes skip
  without advancing), which is what keeps them from drifting apart.
- The editor in `app.c` keeps the original Clay shape: an outer element for
  the background, border and explicit size, and a `GROW` child carrying
  `.custom` for the text. The renderer draws only the glyphs; Clay draws the
  box.
- `FontAtlas` is a file-static global in `font_sdl3.c`. `font_init` stores the
  renderer. `font_set_size` computes metrics during layout; `font_build_atlas`
  lazily rasterizes and uploads one 256×256 RGBA atlas per size at draw time
  (white + coverage, shelf-packed, `STATIC` `RGBA32`, `NEAREST`).
- `font_draw` uses the integer pen loop
  (`pen_x += (i32)roundf(glyph->advance)`) and draws the caret at
  `info->caret` (`-1` hides it); blinking is deferred.
- Input: milestone 4 is **done**. Edit state lives on `AppState`
  (`String input_buffer`, `i32 input_caret`); the buffer starts as a zero-init
  `String`, and `string_grow`'s 0→128 floor is what stops the first insert from
  writing through NULL. `main.c` enqueues `SDL_EVENT_TEXT_INPUT` byte runs
  (copied into `frame_arena`) and `KEY_DOWN` intents (`InputKey`, filtered by a
  single switch with an `INPUT_KEY_NONE` sentinel) via `DLL_PUSH`, and zeroes
  `input_queue` before each poll. `app.c` drains the queue at the top of
  `app_update_and_render`, before `Clay_BeginLayout`: chars insert one byte at a
  time at `input_caret` (which advances with each byte), keys move the caret
  (left/right/home/end) or delete around it (backspace at `caret - 1`, delete at
  `caret` — delete leaves the caret where it is). `TextInput` draws the caret
  from `*caret`. No selection, no wrapping: the caret moves by byte and the box
  is a single line.
- `main` is linked `-rdynamic`; `app.so` resolves `text_measure_width` /
  `text_line_height` / `text_index_at_point` at `dlopen`, the same way it
  resolves every `Clay_*` call.
- Hit testing: 5(a) done — `text_index_at_point` exists and compiles into the
  platform unit. 5(b) not started: nothing calls it yet, the custom child is
  still `CLAY_AUTO_ID`, so no element id is available for
  `Clay_GetElementData`. The mouse therefore still cannot move the caret; only
  keys do.
- Deleted in the simplification pass: `src/text/`, `ui_components.{h,c}`, and
  the split `render_font*` headers. A layer comes back only when a second real
  user appears.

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
- Metric/draw agreement: `text_measure_width` and `font_draw` must use
  the same `(i32)roundf(advance)` step and the same "skip non-printable without
  advancing" rule, or the measured box won't match the glyphs. Both read the
  cached `glyphs[c].advance` filled by `font_set_size`.
- `font_set_size` is the only place that changes metrics or zeroes the glyph
  array (guarded by `metrics_px`). `font_build_atlas` is the only place that
  rasterizes and uploads the texture (guarded by `texture` +
  `pixel_height`), and only `font_draw` calls it. Do not build the texture
  during layout.
- `app.so` must never see SDL or stb includes — it includes only `font.h` and
  passes plain data (`TextDrawInfo`) across the seam.
- `SDL_Event` is a union: `event.text.text` points *inside* the event and is
  overwritten by the next `SDL_PollEvent`. Copy the bytes (as `main.c` does);
  never store the pointer past the event.
- Several `SDL_EVENT_TEXT_INPUT` events can land in one frame; each becomes its
  own queue node, so nothing is dropped.
- Reset the queue once **before** `SDL_PollEvent`, never inside the loop —
  clearing inside loses the events already enqueued this frame.
- A printable key produces *both* a `KEY_DOWN` and a `TEXT_INPUT`. Queue only
  editing keys from `KEY_DOWN`; queueing the character as well inserts it twice.
- Nodes live in `frame_arena`, which `ArenaClear` recycles at the end of every
  loop iteration. The drain must therefore happen in the same frame, after the
  poll loop and before layout, and no node pointer may outlive it. Keep the
  header **by value** in `AppState`: pushing against a local and copying the
  header afterwards drops the `first`/`last` written by later pushes.
- `ArenaPush` zero-fills, so a `PushStruct` node arrives with `next == NULL`.
  That does not apply to the header, which must be zeroed explicitly each frame.
- Do not mutate the buffer during the poll loop. Ordering only exists because
  `app.c` applies events in queue order afterwards; applying text at poll time
  turns `type A, left, type B` into `AB` instead of `BA`.

---

## Non-goals (explicitly out of scope)

- Bidirectional text, complex script shaping, ligatures.
- IME / composition, CJK input, dead keys.
- Unicode grapheme clusters beyond ASCII (documented limitation).
- Font fallback.

Reconsider only if requirements change; these are the expensive parts.

---

## Open questions

- Caret state ownership: **decided** — `String buffer` + `i32 caret` on
  `AppState`, in `app.c` (not yet built). No `anchor` until milestone 5 needs
  it; adding a field later is cheaper than carrying an unused one now.
- Non-ASCII input: `TEXT_INPUT` delivers UTF-8, so `á` arrives as two bytes and
  the ASCII-only buffer inserts both, drawing two unknown glyphs with `caret`
  landing between them. Undecided: drop bytes above `0x7F` on enqueue, or accept
  the corruption until Latin-1 is in scope. Either way a multi-byte sequence
  currently contributes two advances to the measured width.
- Caret color: 3a reused `TextDrawInfo.color`; add `caret_color` only when
  selection highlight makes it necessary.
- Atlas sizes: one size at a time; the atlas is rebuilt when `px` changes.
  Revisit only if two sizes must coexist.
- Kerning: deferred, and effectively blocked for `Quicksand-Semibold.ttf`
  (GPOS only, no legacy `kern` table). `stbtt_GetCodepointKernAdvance` returns 0
  for every pair; genuine kerning would need an offline-baked pair table.
  Accepted limitation.
- Per-line custom elements: not now. One element for the whole editor is
  enough until a feature (variable line heights, gutters, line scrolling) asks
  for more.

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
