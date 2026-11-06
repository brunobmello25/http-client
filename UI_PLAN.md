# UI System Plan — HTTP Client

**Status:** M1 is done — the demo builds, the window resizes and reflows, and the frame arena no longer moves: the arena reserves 64 GB and commits pages on demand, so a push never reallocates and existing pointers stay valid. M2's keyed state table is written: chained buckets (not open addressing), FNV-1a 64 hash, `UI_BoxStateGet` called once per box from `UI_BoxMake_`, `last_frame_index` stamped on both hit and miss, duplicate-key assert on the hit path. Nothing reads `box->state` yet, so no `last_rect`, no `hot`, no interaction. **Work is paused** on the blocking question in "Open question (blocking)" below: whether a separate `UI_BoxState` should exist at all, or whether Ryan's single-node reuse is the required shape. `ArenaClear` moved out of `UI_EndFrame` into `UI_BeginFrame`, where it clears only the build arena about to be used, so the previous frame's tree survives until it is needed again.  
**Project:** `/home/bruno.mello/dev/personal/http-client`  
**Reference articles:** `/home/brubs/dev/dgtlgrove-ui` (all 10 from Ryan Fleury's UI series)  
**Last updated:** 2026-11-06

## Current progress (2026-11-06)

- `src/ui/ui.h`: `UI_Axis2`, `UI_SizeKind`, `UI_Size`, box flags, `UI` context (`root`, `parent_stack`, two build arenas), `UI_Comm`, `UI_BoxMake` params/macro. Size constructors are macros: `UI_Grow(mag)`, `UI_Px(px)`, `UI_Percentage(fraction)`, `UI_Text()`, `UI_Fit()`. `UI_Box` carries `flags`, `parent`/`first`/`next`, `id`, `text`, `size[2]`, `child_axis`, `align`, `padding`, `child_gap`, `border_color`, `border_thickness`, and the computed `computed_rect`, `clip_rect`, `inner_rect`, `intrinsic[2]`.
- Parent stack works: `UI_PushParent` points the new node's `next` at the current top and moves the top; `UI_PopParent` follows `next`; `UI_BoxMake_` takes `box->parent` from the top node and appends via `first`/`next`, handling the empty-parent case. `parent_stack` starts NULL because the arena is zeroed.
- `measure_absolute_values` (post-order): Pixels; Text (`MeasureTextEx`, default font, 24, spacing 0); Fit (sum on the child axis with the gap fencepost, max on the cross axis). Text and Fit both add `2*padding + 2*border_thickness`. Percent/Grow stay 0.
- `measure_dependent_values` (pre-order): computes `padding_box = rect_inset(computed_rect, border_thickness)`, then `inner_rect = rect_inset(padding_box, padding)` and stores it on the node; accumulates fixed/Percent/Grow sizes and gaps, resolves sizes, writes `computed_rect`, advances by `size + gap`, applies cross-axis `align` (start/center/end/stretch), propagates `clip_rect` (the container's `Clip` narrows all its children to `intersect(clip_rect, padding_box)`, otherwise children inherit), recurses.
- `render_box` (pre-order): background, border, children, text. Border is drawn with `DrawRectangleLinesEx(computed_rect, border_thickness)`, with no inset — the stroke fills exactly the band `padding_box` reserves, so a clipping child no longer eats it. Scissor is symmetric per node (begin, re-apply after each child, end) and rects are rounded with `roundf`. Text is drawn at the inner rect's origin.
- `UI_EndFrame`: `measure_absolute_values` → `measure_dependent_values` → `render_box`, then pops the parent (asserting the stack is empty) and advances `frame_index`. It does not clear anything. `UI_BeginFrame` clears `build_arenas[frame_index % 2]` right before building into it, so the other arena still holds the previous frame's tree.
- Keyed state: `UI_BoxState {last_frame_index, id_hash, next_in_hash_table}`; the `UI` context owns `UI_BoxState* box_state_hash_table[1024]` plus `permanent_arena` and `frame_index`. `hash_ui_box_id` is a static FNV-1a 64 in `ui.c`. `UI_BoxStateGet(id)` hashes, indexes with `% 1024`, walks the bucket chain, and returns the matching entry — otherwise it pushes a new node from the permanent arena and links it at the head. `last_frame_index` is stamped on both hit and miss, before the return, and the hit path asserts `last_frame_index != frame_index` (duplicate id built twice in one frame; the assert is compiled out unless `BUILD_INTERNAL`). `UI_BoxMake_` calls it once per box (`box->state`), so one lookup per id per frame; nothing reads `box->state` yet.
- Arena: `ArenaAlloc(commit_size)` reserves 64 GB, commits `commit_size` up front, and `ArenaPushNonZero` commits more pages on demand; it asserts (`Arena out of memory`) only past the reservation. Nothing is ever reallocated or moved, so pointers into an arena stay valid and the old "growth invalidates pointers" risk is gone. The two build arenas are `KB(512)`, permanent/frame arenas in `main.c` are `MB(8)`.
- Hardcoded colors live under `#ifdef ENABLE_HACKY` and are used unguarded on purpose, so removing the flag fails the build until they are deleted.
- `src/app/app.c`: the demo screen is built — container (`Grow`×`Grow`, `padding 8`, `border 2`, axis Y) with a 48px top bar (`border 2`), then a content row (axis X, `gap 8`) holding a sidebar (`Percentage(0.2)`×`Grow`, `border 2`, axis Y, `gap 8`, `Clip`) and a main box (`Grow`×`Grow`, `border 2`, `Clip`) containing a 1000×1000 `child1`. The sidebar holds `sidebar-item1` (`Text`×`Text`, `padding 8`, `border 2`, text "texto") and `button-1`, which is the M1 button-shaped box: `Text`×`Text`, `padding 4`, `border 1`, text "click me!", flagged `DrawBackground | DrawBorder | DrawText | Clickable | HotAnimation | ActiveAnimation`. Those three interaction flags are inert until M2. The sidebar also holds `fit-parent`: `Fit`×`Fit`, `padding 4`, `border 1`, `child_gap 4`, default axis X, containing `fit-child-1` (`Px(40)`×`Px(20)`) and `fit-child-2` (`Px(60)`×`Px(20)`), both `Px`-sized children with `border 1`; it measures 114×30 and is the M1 proof for Fit. `content` has `DrawBorder` but no `border_thickness`, so it draws nothing.
- `build.sh` compiles `src/app/app.c`, which includes `src/ui/ui.c`; `compile_flags.txt` has `-I./src`.

## Open question (blocking) — how Ryan persists per-node state without a separate state type

**Status: unresolved. Nothing about M2 interaction (`last_rect`, `hot`, `hot_t`, `active_t`, `active_key`, `UI_Button`) is written until this is answered from his source, not from the articles' prose. The project is paused until the user is at the machine that has the articles.**

User's constraint, stated 2026-11-06 and non-negotiable: *"if we are following a different approach than what ryan does, thats WRONG. we CAN simplify ryan's approach, but we CANT change it."* Matching his mechanism is the requirement; compressing or simplifying it is allowed; substituting a different mechanism is not. This overrides the earlier assistant recommendation to keep `UI_Box` (per-frame) separate from `UI_BoxState` (persistent). That split was the assistant's invention, not his.

The user's phrasing of the question: Ryan has a way to persist state between frames and query it *without* a separate state struct. What is it?

What is established from Parts 2 and 3 (fetched from dgtlgrove.com on 2026-11-06):

- `UI_Widget` is one struct: tree links (`first`/`last`/`next`/`prev`/`parent`), hash links (`hash_next`/`hash_prev`), `key`, `last_frame_touched_index`, per-frame builder fields (`flags`, `string`, `semantic_size`), computed fields (`computed_rel_position`, `computed_size`, `rect`), and persistent `hot_t`/`active_t`. There is no second state type.
- "On every frame, the tree links section will be rewritten from scratch for the entire hierarchy. The hash links are used to look up the persistent part of the structure every frame."
- Pruning is by `last_frame_touched_index < current_frame_index`.
- `hot` is not stored on the widget: `UI_CommFromWidget` returns `hovering` in the `UI_Comm`, and `hot_t`/`active_t` are the only persistent animation data. There is no per-frame "is hot" bit.

What the articles do **not** state, and what has to be read off his actual code:

1. **Where the widget nodes are allocated.** If the node is both tree node and cache entry, it cannot be a fresh push into an arena that is cleared each frame or every other frame — the same key must resolve to the same bytes. Which arena, and what its lifetime is.
2. **What the make/lookup does on a hit vs a miss**: reuse the existing node in place, or push a new node and copy persistent fields into it? If reuse, exactly what is reset when the tree links are rewritten — a stale `first` would append this frame's children onto last frame's list.
3. **Reset discipline on reuse.** A fresh arena push is zeroed (`ArenaPush`); a reused node is not. Which fields get reset, and how the builder params left at their default (`.padding`, `.align`, ...) do not silently keep last frame's values.
4. **Whether the previous frame's tree is kept alive at all**, and if so what reads it. This decides whether `build_arenas[2]` still has a job for boxes, or is reduced to text copies and `UI_BoxStackNode`s.
5. **How pruning reclaims memory** — free list, bucket unlink only, or nothing.
6. **Where per-key text lives** if the node is reused, since `box->text` currently points into the build arena that gets cleared.

Recorded so it is not re-argued: the two build arenas do not answer this by themselves. They give a one-frame read-only snapshot of the *tree*, not the same *node* across frames; the same key lands at a different address every frame. Carrying persistent fields across that gap is a copy, and a copy is the state struct again. If reading his code shows the copy is in fact what he does, then the copy is what gets implemented — but that is not to be assumed in advance.

**Assistant position, stated plainly: I do not know for certain what his mechanism is.** Parts 2 and 3 imply one node per key reused across frames, but neither specifies allocation, reuse, or reset. Guessing here is what produced the wrong split in the first place.

Remaining issues in this slice:

- Cross-axis `Grow` is a weight share of `inner_cross`; Percent/Grow children inside a Fit parent measure 0 in the absolute pass, per the documented constraint.
- Percent and Grow produce fractional rects (`sidebar` is `0.2 × 864 = 172.8`), so `computed_rect` coordinates are floats and grow-derived edges land on fractions. Anything that reasons about pixel coverage has to account for that (see the measured border artifact below).
- Scissor rects are rounded but not clamped to the window (risk item 8).
- No interaction yet. The state table exists and every keyed box gets an entry, but `box->state` is written once in `UI_BoxMake_` and never read, so there is no `last_rect`, no `hot`, no `UI_Comm` result.

Next: give `UI_BoxState` a `last_rect`, write the box's `computed_rect` into it at the end of the frame, and compute `hot` from the mouse against the previous frame's rect. Then `active_key` in `UI`, `hot/active` animation, and `UI_Button` returning a real `UI_Comm`.

Closed item: M1 acceptance. Window resize reflows correctly, and the frame arena does not grow (it commits pages instead of reallocating, so the old pointer-invalidation failure mode cannot happen).

Closed item: `UI_Fit()` in the demo. `fit-parent` measures 114×30 as predicted (`40 + 60 + 4` on the main axis plus `2*4 + 2*1`), which closes M1's "boxes can use pixels, text size, percent, grow, and fit".

Closed item: `align` looked like a no-op. `UI_BoxMake_` copied flags, size, text, padding, child_gap, child_axis, border_color, and border_thickness, but never `params.align`, so `.align = UI_Align_Center` was dropped at the constructor and `measure_dependent_values` read whatever bytes happened to sit in that arena slot. `ArenaClear` only resets `arena->offset`, it does not zero memory, so a missing field copy surfaces as arbitrary leftover values rather than as a clean `UI_Align_Start` (0). Lesson for new `UI_BoxMakeParams` fields: add the copy in `UI_BoxMake_` in the same edit that adds the param.

Closed item: with the border drawn at `rect_inset(computed_rect, t/2)` the stroke sat 1px inside the reserved band, its inner half overlapped the padding-box clip, and an overflowing child (`child1`) ate it on the right/bottom only — 2px top/left, 1px right/bottom (window capture, 900×600, `main.computed_rect = {198.8, 66, 683.2, 516}`). Border is now drawn at `computed_rect` with no inset. F1 outlines are dropped.

### Vendored raylib facts (verified in `lib/raylib/src`)

- `DrawRectangleLinesEx(rec, thick, color)` draws the stroke **inside** `rec`, not centered on it (`rshapes.c:814-817`): `top = {rec.x, rec.y, rec.w, thick}`, `bottom = {rec.x, rec.y - thick + rec.h, rec.w, thick}`, `left = {rec.x, rec.y + thick, thick, rec.h - 2*thick}`, `right = {rec.x - thick + rec.w, ...}`. So `DrawRectangleLinesEx(computed_rect, t)` occupies exactly `computed..computed+t`, the band that `padding_box` reserves. Adding any inset shifts it inward.
- `BeginScissorMode` takes `int`s; the code rounds with `roundf`, so the scissor edge can fall up to a pixel inside a fractional child clip. A stroke whose inner edge lands on the same coordinate is the one that gets clipped.
- Capture recipe used here: `xwininfo -root -children` to find the window, `xwd -id <id> -out file.xwd`, then parse the header (100 bytes + name, then `ncolors*12` bytes of colormap, then `bytes_per_line` rows of 4-byte pixels, BGRX).

**Pass names (user decision):** the first layout pass is `measure_absolute_values` (bottom-up: Pixels, Text, Fit intrinsic sizes). The second pass is `measure_dependent_values` (top-down: resolve Percent/Grow against the parent's space and assign final positions/sizes; this is what earlier drafts called "arrange").

---

## Operating rules for the assistant

Read these before doing anything in this project.

1. **Never write code.** Do not create, edit, generate, paste, or complete application code. The user types every line by hand.
2. **Never modify source files.** Do not use edit/write on `src/`, `build.sh`, or any other project source. Only this plan document may be edited, and only when the user explicitly asks.
3. **Never produce patches or diffs.** No patch files, no applied changes, no “here is the implementation.”
4. **Guide only.** Answer questions, explain concepts, review code the user pasted, propose designs, give checklists, and point at files/lines.
5. **If the user asks for code**, remind them of this rule and offer prose guidance, API/type descriptions, or review instead. Wait for an explicit rule change.
6. **Start every session by reading this file**, plus the current source files, before giving advice. Re-read the files on disk immediately before any review or claim about what is missing; never rely on what you saw earlier in the session.
7. **Do not commit, push, open PRs, or modify GitHub resources** unless explicitly asked. Global confirmation rules still apply.
8. The project is intentionally hand-written. Preserve that constraint.

The user has explicitly said: “you will *never* write any code, only guide me when/if I ask.”

### What this document is

This file is a context dump written by the assistant, for the assistant. The user does not read it, does not want to be pointed at it, and has not agreed to anything in it just because it is written here. It exists so a fresh session can rebuild the state of the project without re-reading the whole history.

- **Never talk to the user as if he read this file.** No “as the plan says”, no “I recorded that in UI_PLAN.md”, no “check line N”. If a fact matters, say the fact itself.
- “The plan says X” is never an argument. If X matters to the user right now, justify X from the code or from his own words, or drop it.
- Only raise the file when the user raises it first, or when he explicitly asks for something to be written into it.
- Recording something here does not make it a user decision. Locked decisions are the ones he stated in conversation.

---

## Review discipline (non-negotiable)

These rules exist because earlier sessions repeatedly did the wrong thing. Follow them literally.

1. **Trust the disk, not memory.** Re-read `build.sh`, `compile_flags.txt`, `src/ui/*`, and `src/app/*` immediately before claiming something is missing, stale, or wrong. Never act on a picture from earlier in the session.
2. **Review only what is written, against the current milestone step.** Do not list fields, types, flags, constructors, includes, functions, or files the user has not written yet. If an omission does not break the current step (compile, link, or the behavior being built), say nothing about it.
3. **Never turn plan items into “gaps” to resolve.** Items such as `-I./src`, `LoadFontEx`, arena bumps, raylib types, and custom rendering are implementation steps for when the user reaches them. Do not ask the user to do, decide, or confirm them early.
4. **Do not re-open locked decisions.** The Decisions, Data model, and Lifecycle sections are authoritative. Do not ask the user to re-decide anything written there. If a decision is genuinely absent and blocks the current step, ask once, then stop.
5. **Accept “done.”** When the user says a piece is done, it is done for the current step. Do not relitigate it or restate a dismissed point later.
6. **Review means review.** When asked to review, comment on the code that exists. Do not append a wishlist, a “before you move on” list, or a summary of what is still missing.
7. **Answer “why” directly.** If the user challenges a claim, answer that claim; do not restate the original assertion with more detail.
8. **Never assert library or pixel behaviour you have not checked.** Before saying how a raylib call draws, or why a rendered pixel looks wrong: read the vendored source in `lib/raylib/src`, and if the question is about the frame, measure the actual window (recipe above) or ask the code to show the values. Do not reason from what a library "usually" does, from a newer upstream version, or from a plausible mechanism. A wrong mechanism invented to explain a gap is worse than "I don't know yet".
9. **Only name variables that are in scope.** Before telling the user to use an expression, check the function they are editing can see every symbol in it. `padding_box` is a local of `measure_dependent_values`; `render_box` cannot use it.
10. **Correct yourself out loud.** When new evidence kills an earlier claim, say plainly that the earlier claim was wrong and what the evidence is, before moving on. Do not quietly switch to the right answer.
11. **Present tense is reserved for what is on disk.** Describe a function by what its code does right now, never by what it is meant to do later or by what a later piece will read from it. If a field is written and never read, say “written, never read”. Do not invent a downstream consumer to make an argument coherent — that is how “nothing reads `box->state` yet” turns into the false claim that “everything downstream reads `box->state`”.

---

## Explanation discipline (assistant)

The user has repeatedly asked for teaching, not task dumps. These rules record the complaints and are non-negotiable:

1. **Assume this is the user's first UI implementation.** Explain the underlying model from first principles before any procedure. Define terms like intrinsic, computed rect, clip, and child axis in plain language.
2. **Do not dump step lists.** A numbered plan with five steps is not an explanation. Explain the *why* and the dependency direction, use a concrete numeric example, then let the user pick the next step.
3. **When the user says they do not understand, stop adding steps.** Re-explain the same concept with a smaller example; do not widen the scope or repeat the list with more words.
4. **Do not contradict stated intent.** `ClearBackground(PURPLE)` is intentional debug scaffolding so undrawn areas stand out. The root is supposed to paint the full window and hide it. Never suggest removing the root's draw flags.
5. **Separate choices from invariants.** `child_axis = Y` on the root is a choice that matches the demo (top bar, then a content row), not a rule. Say so.
6. **Respect simplifications.** The user removed `last`/`prev` on purpose; do not call them missing or ask for them back. Append walks `first`/`next` and must handle the empty-parent case.
7. **Use the user's names.** The layout passes are `measure_absolute_values` and `measure_dependent_values`; do not reintroduce "measure/arrange" as if they were different things.

---

## Goal

Build a small immediate-mode UI system for an HTTP client written in C with raylib. The immediate needs are:

- draw boxes
- draw text
- lay out rows, columns, padding, gaps, fills, and percentages

The system must be simple enough to understand and hand-write, but structured so it can grow into the real HTTP-client interface without a rewrite.

## Non-goals for v1

- custom GPU renderer or instanced shader
- rounded corners, gradients, drop shadows
- text wrapping and multiline editing
- keyboard/gamepad navigation
- popups, dropdowns, tooltips
- docking, multiple windows, windowed lists
- retained widget hierarchy
- theming system

These are later phases, not reasons to complicate the first version.

---

## Source guidance

| Article | Takeaway used here |
|---|---|
| Part 1: The Interaction Medium | Keep a small core and put most code in builder code. Provide common widget fast paths plus escape hatches. Appearance and animation matter. |
| Part 2: Every Single Frame (IMGUI) | Immediate-mode builder API. Build a box hierarchy every frame. Parent stack. Offline autolayout. Persistent keyed cache. One-frame-stale rectangles for input. `hot_t`/`active_t`. |
| Part 3: The Widget Building Language | One box type plus feature flags, not widget-kind structs or unions. `UI_Button` is just a helper. Memory is cheap; 1,000 boxes is not a problem. |
| Part 4: The Widget Is A Lie | A “widget” is composed from multiple boxes. Complex widgets are decompositions: list box, text field, menu bar, keybinding display. No hidden state in the core. |
| Part 5: Visual Content | Spacers are featureless boxes. Style stacks reduce repetition. Windowing can use spacers later. |
| Part 6: Rendering | A unified renderer can express rectangles, text, icons, borders, gradients, rounded corners, and shadows. For v1, raylib primitives are the simplest implementation of the same idea. |
| Part 7: Where IMGUI Ends | Tabs, windows, panels, and other entities belong to builder/app state, not the core. Use a command buffer for important mutations. |
| Part 8: State Mutation, Jank, and Hotkeys | Encode state changes as commands/deltas and apply them before building the UI. Avoid changing state mid-frame while other code still uses the old state. |
| Part 9: Keyboard and Gamepad Navigation | Keyboard selection is a filtered depth-first traversal of clickable boxes. Interface stack for navigation scopes. Deferred for v1. |
| Bonus: Simple Single-Line Text Input | Model editing as `TextAction` → `TextOp`. Use cursor + mark. Avoid branching on “is there a selection?” by always having a selection range. |

---

## Decisions

- **Demo screen first.** M1 proves boxes, text, and layout with a generic screen before the HTTP-client shell.
- **Two-pass layout.** First pass is `measure_absolute_values` (bottom-up: Pixels, Text, Fit intrinsic sizes). Second pass is `measure_dependent_values` (top-down: resolve Percent/Grow against the parent's space and assign final positions/sizes; formerly called "arrange"). Use the previous frame's rectangles for input. Do not start with a single-pass layout and rewrite later.
- **Root stacks vertically.** `root->child_axis = UI_Axis2_Y`: first child is the top bar, second is a content row whose own `child_axis` is X (sidebar + main). This is a layout choice, not a constraint on other boxes.
- **Debug clear color is intentional.** `ClearBackground(PURPLE)` exists so an undrawn area is obvious. The root keeps `DrawBackground | DrawBorder | DrawText` so a correct frame covers the window. Do not remove the root draw flags.
- **One `UI_Box` type plus flags.** No `Button`/`Checkbox` structs, no `UI_WidgetKind` enum, no unions.
- **Per-frame tree, persistent state.** The box tree lives in the frame arena. Cross-frame state is keyed by a stable string ID and lives in a persistent arena.
- **Deferred rendering.** Builder code only constructs boxes and consumes interaction. Layout runs after the build; rendering runs after layout.
- **raylib primitives for rendering.** `DrawRectangleRec`, `DrawRectangleLinesEx`, `DrawTextPro`, `BeginScissorMode`. A custom batcher/shader is a later escape hatch.
- **No text wrapping or keyboard navigation in v1.** Add them after the core is stable.
- **No `##`/`###` key syntax initially.** Require explicit unique IDs for interactive boxes.

---

## Architecture

### Core vs builder

- **Core** (`src/ui/`): box type, flags, parent stack, style stack, size model, layout, rendering, interaction, persistent cache.
- **Builder** (`src/app/app.c` initially): the actual screens. Uses the core. App-specific widgets are built from boxes and thin helpers, not added to the core.

### Files

- `src/ui/ui.h` — public types, enums, macros, API
- `src/ui/ui.c` — builder, cache, layout, render, interaction
- `src/ui/ui_text.c` — text editing (`TextAction`/`TextOp`), added in M3
- `src/app/app.h` — `AppState`, `UI *`, app entities
- `src/app/app.c` — init, frame loop, builder code, demo screen
- `src/main.c` — only arena size changes
- `build.sh` — compile the new UI sources into `app.so`
- `compile_flags.txt` — add `-I./src` if includes use `ui/ui.h`

---

## Data model

### `UI_Box`

Per-frame node in a frame arena. Fields:

- tree links: `parent`, `first`, `next` (no `last`/`prev` yet; append walks to the end and handles an empty parent; adding them back is optional later)
- `key`: 64-bit hash of an explicit string ID; zero means transient
- `flags`: bitmask of features
- `child_axis`: X or Y
- `size[2]`: semantic width and height
- `align`: cross-axis alignment (start, center, end, stretch)
- `padding`, `gap`
- `text`: copied into the frame arena with a NUL terminator
- computed fields: `computed_rect`, `clip_rect`, `intrinsic[2]` (both rects are `Rectangle`)

### `UI_Size`

Five kinds:

- **Pixels** — exact value
- **Text** — measured text size plus padding/border
- **Percent** — fraction of the parent's inner size
- **Grow** — weighted share of leftover space
- **Fit** — sum of children along the child axis, max along the cross axis

Convenience constructors: `UI_Px`, `UI_Text`, `UI_Percentage`, `UI_Grow`, `UI_Fit`.

Percent and Grow are relative to the parent's inner size after padding and border. Do not use them inside a Fit parent unless the parent has a known minimum size.

### `UI_BoxFlags`

At least:

- `DrawBackground`
- `DrawBorder`
- `DrawText`
- `Clickable`
- `Clip`
- `ScrollX`
- `ScrollY`
- `HotAnimation`
- `ActiveAnimation`
- `TextInput`
- `KeyboardFocusable`

A button is a box with `Clickable | DrawBackground | DrawBorder | DrawText | HotAnimation | ActiveAnimation`.

### `UI_BoxState`

Persistent, keyed state:

- `key`
- `last_frame`
- `last_rect`
- `hot_t`, `active_t`
- `scroll_x`, `scroll_y`
- `active`
- `cursor`, `mark` for text input
- `text_scroll`

Stored in a fixed-capacity open-addressing hash table in a persistent arena. Prune entries not touched for N frames.

### `UI_Style`

One struct for visual defaults:

- background, hot background, active background
- border color
- text color
- font size
- border thickness
- padding
- gap
- corner radius

Use a style stack with push/pop. This is simpler than Part 5's per-property stacks; split later if needed.

### `UI_Comm`

Interaction result:

- `clicked`
- `pressed`
- `released`
- `hovering`
- `dragging`
- `mouse`
- `drag_delta`

`UI_Button` returns a `UI_Comm` so builder code can write `if (UI_Button(...).clicked) { ... }`.

### Public API shape

- `UI_BeginFrame`, `UI_EndFrame`
- `UI_BoxMake`
- `UI_RowMake`, `UI_ColumnMake`, `UI_TextMake`, `UI_Spacer`
- `UI_PushParent`, `UI_PopParent`, `UI_Parent` macro
- `UI_PushStyle`, `UI_PopStyle`
- `UI_CommFromBox`, `UI_Button`
- text input helper in M3

No function may be named exactly like a typedef in C. The type is `UI_Box`; the constructor is `UI_BoxMake`.

---

## Frame lifecycle

Follow Part 8's ordering:

1. `UI_BeginFrame` — read input, reset per-frame tree, create root sized to the window.
2. Builder code — create boxes, consume interaction, return commands/deltas.
3. `UI_EndFrame`:
   - `measure_absolute_values`: intrinsic sizes, post-order
   - `measure_dependent_values`: Percent/Grow, positions, sizes, and clip rectangles, pre-order
   - render with raylib, painter's order
   - update and prune persistent cache
   - update focusable list for next frame
4. App clears the frame arena.

Interaction uses `last_rect` from the previous frame. This is the accepted one-frame delay from Part 2. Rendering always uses the current frame's layout.

---

## Layout

### `measure_absolute_values` (post-order)

The name is the user's. This pass computes sizes that are knowable without the parent: Pixels, Text, and Fit. For each box and each axis:

- Pixels → value
- Text → measured text plus padding and border
- Fit → if it has children: sum child intrinsic sizes along the child axis plus gaps and padding; cross axis uses the largest child plus padding and border
- Percent/Grow → zero for now, because they depend on the parent and are not absolute

### `measure_dependent_values` (pre-order)

For each box with an outer rectangle:

1. Compute the inner rectangle after border and padding.
2. Along the child axis:
   - fixed children take their intrinsic sizes
   - Percent children take `fraction * inner_main`
   - Grow children split whatever remains by weight
   - place children sequentially with `gap`
3. On the cross axis:
   - resolve Pixels/Text/Fit/Percent/Grow normally
   - apply start/center/end/stretch alignment
4. Compute the child clip rectangle as the intersection of the parent clip and this box's rectangle when `Clip` is set.
5. Recurse.

### Overflow

No shrink-under-pressure solver in v1. If children do not fit, they overflow or are clipped. Add the article's strictness/overflow pass only when a real screen needs it. It slots into `measure_dependent_values` without changing builder code.

### Scroll

- `ScrollX`/`ScrollY` subtract the cached scroll offset from child positions.
- Clamp the offset to content size minus view size.
- Clip the container.
- Scrollbars are later.

---

## Rendering

After layout, traverse the tree and draw:

- background: solid rectangle
- border: rectangle outline
- text: measure for alignment, then draw with the same font and size used for measurement
- clipping: push a scissor rectangle for clipped subtrees, then pop
- hot/active: lerp colors using `hot_t`/`active_t`

Paint order is tree order: parent, children, text on top. This is enough for the HTTP client.

Do not build a custom renderer yet. raylib already batches. Keep the flags and style data in a shape that a custom renderer could consume later.

---

## Interaction and cache

- Read mouse state at frame start.
- Look up persistent state by key.
- `hot`: mouse is inside `last_rect`.
- `active_key` lives in the `UI` context: set on press over a hot box; clear on release.
- `clicked`: release while hot and `active_key` matches.
- `pressed`/`released` come directly from mouse state.
- `dragging`: active and mouse moved.
- `hot_t` and `active_t` use self-correcting exponential smoothing with `dt`.
- Transient boxes have no cache and cannot be interactive.

V1 assumes interactive boxes do not overlap. When dropdowns or tooltips arrive, add an explicit topmost/pre-hit-test pass over the previous frame's layout, as Part 4 describes.

### Keyed state table (M2, built shape)

The agreed sketch was a flat open-addressing array. What got written is **separate chaining**, and it works; do not push him back to the array.

- The `UI` context holds `UI_BoxState* box_state_hash_table[1024]` directly (8 KB inside `UI`, which lives in the permanent arena). Bucket heads are pointers, so NULL is the empty sentinel and no hash value needs fixing up.
- Key is a 64-bit FNV-1a hash of the explicit `id` string, `static hash_ui_box_id` in `ui.c`. It walks bytes until the NUL, so `id` must be a real C string; every box in `app.c` passes a literal.
- Lookup: `index = id_hash % 1024`, walk `next_in_hash_table` comparing `id_hash`. On a miss, push a `UI_BoxState` from the permanent arena and link it at the head of the bucket.
- `last_frame_index` is stamped on hit and miss, before returning, so it always means "last frame this id was looked up". The hit path asserts it was not already the current frame — that is the duplicate-id check, and it is compiled out unless `BUILD_INTERNAL`.
- One lookup per box per frame: `UI_BoxMake_` stores the result in `box->state`. Anything that needs the state later must read it through the box, not call `UI_BoxStateGet` again, or the duplicate assert fires on a legitimate re-read.
- No deletion and no pruning. Chaining survives a stale link, but entries accumulate; clear the whole table when pruning is actually needed.
- Entries are created for every box that goes through `UI_BoxMake_`, so the rule is "keyed means it has state". The root is built directly in `UI_BeginFrame` and has none.
- Collision of hashes (not ids) would silently merge two boxes' state. 64 bits makes that theoretical, not worth handling now.
- State is not just the rect: `last_rect`, `hot_t`, `active_t`, scroll offsets, and later the caret all belong in this struct.

---

## Text input (M3)

Follow the bonus article:

- `TextEditState` stores `cursor` and `mark` per box key.
- `TextActionFromEvent` maps key + modifiers to flags, a high-level delta, and an optional codepoint.
- `TextOpFromStateAndAction` resolves navigation, selection, deletion, copy/paste, and insertion.
- Apply the `TextOp` to the `String` owned by `AppState`.
- Clamp cursor and mark after edits.

Support at minimum:

- left/right
- Shift + left/right
- Home/End
- Shift + Home/End
- Backspace/Delete
- textual character insertion
- Ctrl + C/X/V
- Ctrl + left/right word movement (can follow after basics)

Single-line only:

- clip the container
- keep the caret visible by adjusting `text_scroll`
- blink the caret
- use raylib codepoint functions for UTF-8 navigation and `CodepointToUTF8` for insertion
- use raylib clipboard functions for copy/paste

---

## App entities and state mutation

Follow Part 7:

- Tabs, sidebar collections, open requests, and panel split percentages belong to `AppState`.
- The UI core does not own windows, tabs, or panels.
- Build UI for each app entity from app state.

Follow Part 8 for important mutations:

- Use a small command buffer for actions like send request, add/delete request, close tab.
- Apply commands at the start of the frame, before builder code.
- Do not free or mutate lists in the middle of a UI build.

---

## Build and integration

- `main.c` includes `base_arena.c` and `base_string.c`; those symbols are exported to `app.so` via `-rdynamic`.
- Text-editing helpers should live in `app.so` (e.g. `ui_text.c`) so hot reload picks them up. Avoid adding them to `base_string.c` unless a restart is acceptable.
- Arenas reserve 64 GB and commit on demand (done): `ArenaPushNonZero` commits pages instead of reallocating, so nothing moves and pointers stay valid. `Arena out of memory` asserts only past the reservation. `main.c` allocates the permanent and frame arenas at `MB(8)` each.
- Load the font at a fixed size (e.g. `LoadFontEx` at 32 or 48) and draw at the sizes defined by the style.

---

## Milestones

### M1 — Static core + demo

Implement:

- `UI_Box`, flags, size kinds, parent stack, style stack
- `measure_absolute_values` and `measure_dependent_values` passes
- raylib rendering with clipping
- demo screen: top bar, left sidebar, main content, nested boxes and text

Acceptance:

- window resizes and reflows correctly
- text measures and draws with the same font/size
- padding, gaps, percent, grow, and fit behave as described
- no visual glitches from clipping

### M2 — Interaction and persistent cache

Implement:

- keyed state table, last rectangles
- hot/active/pressed/clicked
- button helper
- hover/press animation

Acceptance:

- button responds to hover, press, release, and click
- animation is smooth
- duplicate keys are detected in debug
- interaction does not require per-widget builder state

### M3 — Scrolling and single-line text input

Implement:

- scroll containers with wheel input and clipping
- text input using `TextAction`/`TextOp`
- caret, selection, horizontal scroll, clipboard

Acceptance:

- response pane scrolls with the wheel
- URL field accepts typing, backspace, arrows, Home/End, and Shift-selection
- caret stays visible while typing
- copy/paste works

### M4 — HTTP-client shell

Implement:

- sidebar collections
- method + URL bar + Send button
- request tabs
- request/response panes
- command buffer for app actions
- mock request/response flow

Acceptance:

- can switch tabs
- can type a URL
- Send produces a mock response
- deleting a request does not corrupt the frame

### M5 — Polish

- Tab/Shift+Tab focus
- Enter/Space activation
- dropdowns and tooltips from pre-built roots
- rounded corners/shadows
- wrapping/multiline text
- windowed lists
- optional custom renderer

---

## Deliberate simplifications

| Article feature | V1 choice |
|---|---|
| Five-stage strictness/overflow solver | `measure_absolute_values` + `measure_dependent_values` + clipping |
| Custom instanced shader renderer | raylib primitives |
| Per-property style stacks | One style struct stack |
| `##`/`###` key syntax | Explicit unique IDs |
| Retained widget hierarchy | Rebuild every frame |
| Widget-kind enums/unions | One box type plus flags |
| Keyboard navigation and interface stack | Deferred |
| Text wrapping, windowing | Deferred |

---

## Risks and prerequisites

1. **Arena growth (resolved).** `ArenaAlloc` reserves 64 GB and `ArenaPushNonZero` commits pages on demand, so a push never reallocates or moves the arena, and pointers stay valid. Past the reservation it asserts `Arena out of memory` instead of growing.
2. **`string_from_cstr` does not NUL-terminate.** Use a UI helper that copies into the frame arena with a trailing NUL, or always use `string_to_cstr`.
3. **`TextFormat` uses a static ring buffer.** Never store its pointer in a box. Copy immediately.
4. **Duplicate IDs collide.** Assert or warn in debug. Loops must use unique IDs.
5. **Hot reload and struct layout.** UI state lives in `app.so`, so code edits hot reload, but changing `UI` or `AppState` layouts while running can corrupt state. Restart after structural changes.
6. **One-frame input lag.** Accepted tradeoff. The first frame a box appears, it cannot be clicked.
7. **`MeasureTextEx` and `DrawTextPro` must use the same font size and spacing.** Otherwise measurement and rendering disagree.
8. **Scissor rectangles are integer-valued.** Intersect and clamp to the screen before calling raylib.

---

## M1 definition of done

M1 is done when:

- the app starts with the demo screen and no crashes
- the demo contains a top bar, sidebar, content area, nested boxes, labels, and at least one button-shaped box
- resizing the window produces correct reflow
- all text is measured and drawn with the same font settings
- boxes can use pixels, text size, percent, grow, and fit
- clipping works for at least one nested region
- the frame arena survives a full frame without growth (it commits pages instead of reallocating — verified)

---

## Next session checklist

1. Read this file and the current sources: `src/main.c`, `src/app/app.h`, `src/app/app.c`, `src/base/*`, `src/ui/*`, `build.sh`, `compile_flags.txt`.
2. Confirm the operating rules: **no code from the assistant**, plus the **Review discipline** and **Explanation discipline** sections.
3. **Do not continue M2 yet.** The first thing to settle is the blocking question above ("Open question (blocking) — how Ryan persists per-node state without a separate state type"), read from his code with the articles in front of both of you. M2 stopping point for reference: the keyed state table is done (chaining, FNV-1a, one lookup per box in `UI_BoxMake_`, stamp on hit and miss, duplicate assert), `box->state` is written and never read, and no `last_rect`/`hot_t`/`active_t`/`active_key` exists. Whether `UI_BoxState` survives at all depends on that answer.
4. After that question is answered, continue M2 by explaining only the current step in prose, from first principles and with a concrete example, then wait for the user to implement. Do not dump a step list and do not plan ahead.
5. Review the user's existing code when asked; do not rewrite it and do not list what they have not written yet.
6. Do not ask the user to re-confirm decisions already recorded in this file.
7. Keep the demo screen generic until M4.
