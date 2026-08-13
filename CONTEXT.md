# CONTEXT.md — HTTP Client: Renderer & UI Work

> Session handoff file. Everything we discussed about structuring the renderer, the UI
> layer, the arena, and the future software→hardware rendering path. Read this to resume
> where we left off. Last updated: 2026-08-13 — **Steps A/B/C DONE. Step D.1 C1 DONE
> (commit 5c65d48 "draw layer"): the `draw/` authoring layer landed end-to-end — app.c
> speaks only `D_Rect2D`, loop is Ryan's shape, hot-reload fixed via `-export-dynamic`.
> Builds + renders, ZERO warnings. Step D.1 **C2 DONE (2026-08-13)**: clip + transparency
> stacks, the bake in `D_Rect2D_`, all 4 review fixes, and the visible app.c proof
> (box clipped to panel bounds, panel at 50% transparency) — DoD MET. ACCEPTED DEVIATION
> (user decision): baking produces "styled" clips (the clipped shape keeps its own
> radius/softness/border at the cut edges — e.g. the white box shows a rounded border at
> the clip line, not a hard scissor cut). Kept intentionally until D.2 converges to
> proper scissor clipping without geometry baking (§7). Next session: D.2 — growable
> batches/passes + Ryan's stack-generation model.**

---

## 1. Goal

A personal HTTP client app (C, Linux, X11) built to learn well-structured low-level
graphics code, modeled **closely on Ryan Fleury's "Digital Grove" (root_basic)**
architecture. The whole `root_basic/` tree is vendored into this repo as reference.

Current pipeline vision:
- software renderer **now** (SDF-ish rounded + "fuzzy" rects),
- use it to define the **OS/platform abstraction** later,
- eventually a **hardware (GPU) backend** behind the *same* render API.

Commit history so far: `formatting`, `vec2 union`, `drawing software rendered backbuffer`,
`wip software renderer`, `begin rasterizer`, `add assert`, `window basic stuff done`,
`wip: rasterizer`, `vec2 operations`, `wrapping up rasterizer`, `rasterizer done i think`,
`update context`, `start wiring stuff to linux_main`, `adjustments`, `update context`,
`softare rasterizer working with rects` (394aea8), `update context`, `add defer loop`
(da19ce1), `update context`, `wip: start draw layer` (c4f57a6, draw_core.h skeleton),
`update context`, `draw layer` (5c65d48, C1 complete — 2026-08-12), `update context`,
`tooling adjusts` (9ebc022 — compile_flags gets `-Wno-initializer-overrides`, clangd's
name for `-Woverride-init`; gcc 11.4 silently accepts unknown `-Wno-*`, so one flag
serves both compilers), `wip: rect clipping` (ce17765, clip API part of C2),
`context` (30b00fc), `.idea ignore` (2c7d82b).

---

## 2. How we work

- **HARD RULE: the assistant NEVER writes code, files, or runs build/editing commands.**
  This was stated 3 times across 3 sessions and is non-negotiable. The assistant is a
  guide/teacher only: it reads files, explains, plans, and reviews. The USER types all
  code. This applies regardless of plan/build mode — in build mode the assistant's job is
  still only to guide and review, never to touch the user's code for them.
- When a change is needed, the assistant says *what* to type (with enough precision that
  the user can write it) and then reviews the user's edit by reading files after each step.
- **Usage-first workflow (2026-08-11)**: the user does NOT write plumbing before it has a
  caller. Helpers like `DeferLoop`/`R2F32P` are written only at the exact moment their first
  usage lands (same edit, or a chunk later — not a chunk earlier). Consequence for Step D.1:
  the standalone "helpers-only" chunk was dropped; each helper folds into the chunk where
  its first caller appears (`DeferLoop` → `D_BucketScope`, `R2F32P` → the app's rect
  literals). The assistant should present edits in this order: usage code first, then the
  helper it needs.
- **Build**: `build.sh` compiles a **single TU** — `gcc src/linux_main.c -g -Wall -lX11 -lm`
  (into `data/app`; `-lm` added at Step C — `base_math.c`'s `sqrtf`/`fabsf` and the
  rasterizer's `floorf`/`ceilf` need libm; `-export-dynamic` added at Step D.1 C1 for the
  hot-reload binding). Every `.c` file is `#include`'d into
  `linux_main.c`, Ryan-style (like `root_basic/code/g0/g0_main.c` includes everything).
  Keep that pattern.
- `compile_flags.txt` = `-g -Wall -DBUILD_INTERNAL -DBUILD_HOT_RELOAD` (synced with the
  LSP via clangd; flag split in §6.10).
- Claude-use conventions (from ~/.claude/CLAUDE.md): always add a `Co-Authored-By`
  trailer on commits/PRs; never `git commit --amend` (PRs get squashed); Linear team = `ISP`.

---

## 3. The architecture — how Ryan defines rendering + UI (layers)

Ryan does **NOT** use an enum-of-commands / display-list model. It is three layered
pieces of *typed data*, plus a backend:

1. **`ui/`** (`root_basic/code/ui/ui_core.h`, `ui_draw.c`) — widget tree, hit-testing,
   hot/active state machine. **Never touches rendering directly.** `UI_Draw()` walks boxes
   depth-first and *emits* draw calls via the draw layer.
2. **`draw/`** (`root_basic/code/draw/draw.h`, `draw.c`) — the `D_` immediate-mode layer:
   `D_Rect2D`, `D_StyledRuns2D`, `D_Push*/D_Pop*/D_Top*` stacks for clip, transform,
   transparency, blend. Each call pushes a **typed instance struct** (`R_Rect2DInst*`)
   into an arena-backed "bucket". A bucket = pass list of typed batches grouped by render
   state (texture, sampler, transform, clip, blend).
3. **`render/`** (`root_basic/code/render/render_core.h`) — the contract: typed instance
   structs, `R_Batch`/`R_BatchList` (homogeneous arrays), `R_Pass`/`R_PassList`,
   `R_Handle`, `R_Tex2D*`, and the backend API below.

**The backend API (identical for software & GPU):**
```c
r_function void R_Init(CmdLine *cmdline);
r_function R_Handle R_WindowEquip(OS_Handle window);   // renderer CREATES its own framebuffer
r_function void R_WindowUnequip(OS_Handle window, R_Handle window_eqp);
r_function R_Handle R_Tex2DAlloc(...);
r_function void R_BeginFrame(void);
r_function void R_EndFrame(void);
r_function void R_WindowStart(R_Handle window_eqp, Vec2S64 resolution);
r_function void R_WindowSubmit(R_Handle window_eqp, R_PassList *passes);
r_function void R_WindowFinish(R_Handle window_eqp);
```
(`render_core.h:318-333`.) The repo ships one raw backend, d3d11 (`render/d3d11/`).
**We are writing the software backend** — same header, different `.c`.

**Frame loop** (Ryan's shape, from `root_basic/code/samples/samples_ui_main.c:228-336`):
```
R_BeginFrame → D_BeginFrame → UI_BeginFrame
  per window:
    R_WindowStart
    D_BucketMake + D_BucketScope(arena, bucket) { UI_BeginBuild(window, events, dt) … UI_EndBuild; UI_Draw(); }
    D_Submit(window_r, bucket)
    R_WindowFinish
UI_EndFrame → D_EndFrame → R_EndFrame
```
Our `linux_main.c` mirrors this literally (D_BucketScope takes an already-made bucket —
see §8 D.1). Note the asymmetry is NOT begin-vs-end: BeginFrame/EndFrame and
WindowStart/WindowFinish are renderer lifecycle, called by the loop; only `R_WindowSubmit`
is hidden under `D_Submit` (draw owns the bucket, so draw hands it over).

**Key references to keep:** `R_Rect2DInst` (`render_core.h:75-86`), `D_Rect2D` params
(`draw.h:265`), `R_BatchListPush` growable-batch trick (`render_core.c:86-124`),
`R_D3D11_WindowEquip` per-window struct (`render_d3d11.h:196-225`), handle encode/decode
(`render_d3d11.c:89-101`), swapchain equip/start/finish (`render_d3d11.c:585-646, 782-803, 1610-1619`).

---

## 4. Vocabulary & lessons learned

- **radii** = plural of radius. A rect has 4 corners; Ryan stores `corner_radii[Corner_COUNT]`
  (one per corner) so each can differ. One shared number = all corners equally round.
- **dst_rect vs src_rect**: dst = destination = where on screen; src = source = a sub-rect
  of a texture, only used when sampling images/text. We dropped src (no textures yet).
- **Opaque handles**: an ID you can't interpret; only the impl decodes it. Ryan's `R_Handle`
  is **256-bit** (`union { u64 u64[4]; u32 u32[8]; }`) — NOT 128-bit as once said. It's big
  so any backend (window/texture/buffer) can pack pointer + type tag + ids into one token,
  and the public type never needs to grow. We only use slot `u64[0]` as a casted pointer.
- **`OS_Handle`** = `struct { u64 u64[1]; }` (8 bytes — "just a pointer"). Opaque means
  *semantically* opaque: the layout lives in the header (callers need `sizeof`), but the
  meaning is private.
- **"Equip"** = Ryan's verb for "attach the renderer to this OS window once, get a token".
  `R_WindowEquip(OS_Handle) → R_Handle`. Unequip releases. Renderer owns its buffers; OS
  owns the window.
- **`R_WindowStart` naming**: in Ryan's contract Start/Finish bracket a window's FRAME
  (start = acquire target, called every frame, resolution param lets it notice resizes;
  d3d11: `render_d3d11.c:782-803`). Our lean API only calls it on resize — so it reads as
  "resize" — but we KEEP the name (matches the Ryan header; adopted per-frame when the
  draw layer lands). User's own `// TODO: maybe windowstart isn't the best name` notes it.
- **Who owns pixels?** The **renderer**. d3d11: swapchain created by the renderer at equip,
  presents itself (`swapchain->Present`). Software: renderer allocates its own pixel buffer,
  presents via the OS (`OS_PresentPixels` = X11 `XPutImage`). The OS layer only loans the
  renderer (a) window identity and (b) virtual memory. Never pass `void *pixels` through
  `renderer.h` — that leaks the software impl into the contract.
- **`OS_PresentPixels`** is OK: "put a CPU pixel buffer on this window" is an honest OS
  capability; a GPU backend simply uses the swapchain instead. OS may expose several
  presentation primitives. What must stay backend-agnostic is `renderer.h`.
- **Pixel pack/unpack is impl-private**: `Vec4F32FromPacked`/`PackedFromVec4F32` are
  `internal_fn`s in `software_renderer.c`, NOT in `renderer.h` — the `0xAARRGGBB` layout is
  a software detail; a GPU backend never unpacks a u32. The buffer is opaque (pack alpha
  always 0xFF; decode sets `.a = 1.0f`); coverage is baked into RGB by the blend.
- **Where's Ryan's entrypoint?** No `main()` in the app tree. Real `main()` lives in the OS
  backend (`os/core/win32/os_core_win32.c:1387`, gated on `BUILD_ENTRY_POINT_DEFINING_UNIT`,
  default `!BUILD_SUPPLEMENTARY_UNIT` per `base_ctx_crack.h:190`); it calls
  `BaseMainThreadEntry(EntryPoint, argc, argv)` (`base/base_project.c:6`) which sets up the
  thread ctx, parses argv into `CmdLine`, and conditionally calls every `*_Init()` in
  dependency order (gated on `#if defined(...)`), then calls the app's `EntryPoint(CmdLine*)`
  defined by the app TU (`g0/g0_main.c:80`, `samples/samples_ui_main.c`), which #includes
  every `[h]` and `[c]` (single TU). The app layer never defines `main` and never calls
  `R_Init`/`D_Init` — platform swap = zero `#ifdef`s in app code. Our `linux_main.c` is a
  fused hybrid today (OS backend + app TU); Step D.5 splits it.
- **draw vs render**: draw (`D_`) = authoring/recording layer — decides WHAT to draw and
  under what state (clip/transparency/transform), pushes typed instances (`R_Rect2DInst`)
  into an arena bucket; never touches pixels. render (`R_`) = execution layer — owns
  resources (pixel buffer) and rasterizes the typed data; backend-agnostic (CPU now, GPU
  later). The seam: both speak typed instance structs; UI → D_ → R_ (one-way). Payoff: app
  code never changes when the renderer backend is swapped.
- **C gotcha `f()` vs `f(void)`**: in every C standard through C17, `()` means "any
  arguments" (old-style declaration); only C23 treats it as no-args. C++ treats `()` as
  no-args. Use `(void)`. We target gcc default (C17).
- **`AlignPow2(x, b)`**: rounds `x` UP to the next multiple of a power-of-two `b`:
  `((x)+(b)-1) & ~((b)-1)`. Used to align arena `pos`/sizes.
- **Mem wrappers** (`base_core.h`): thin wrappers over `<string.h>` — `MemorySet/Zero/Copy`,
  `MemoryZeroStruct/Array`, `MemoryCopyStruct`. Why: one place to instrument (ASan/asserts),
  typed variants, keeps raw libc off the layers. `// TODO: ditch libc dependency` exists.
- **`do { } while (0)` macro idiom**: makes a multi-statement macro a single statement so it
  survives `if/else` without dangling-else bugs; empty bodies become valid statements.
- **`current` in `Arena`** self-refers (`Arena *current`) because with chaining the arena is
  a linked list of blocks and `current` = "which block I'm bumping into now". `ArenaAlloc`
  sets `current = arena`; an overflow push allocates a new block and repoints it. In our
  minimal single-block version it stays self-referential (kept for chaining-compat).
- **Arenas are not a raw `void *` block**: the same allocation begins with the `Arena` header
  struct, then the free bump region. `ArenaPush` returns `base + pos` and advances `pos`.
  Ryan reserves 128 bytes of header (`ARENA_HEADER_SIZE`, `base_arena.h:10,45`) + a
  `StaticAssert`; we use `sizeof(Arena)` — and `ArenaAlloc` adds it to your size internally
  (fixed 2026-08-11), so callers stay ignorant of the header.
- **`internal_fn`** = `#define internal_fn static` (`base_core.h:79`) — Ryan's spelling for
  file-local helpers. `Assert(expr)` (`base_core.h:82-89`) = debug-only crash (gated on
  `BUILD_INTERNAL`), a no-op in release builds.
- **`OS_Reserve` returns `NULL` on failure** (calloc semantics today; same contract when it
  becomes real mmap). Check `Assert(pixels != NULL)` — OOM is a fatal event, no graceful
  recovery path. Note: `-Wall` does NOT flag unused function *parameters* (only unused
  locals/statics) — an unused `OS_Handle window` param in `R_WindowUnequip` is fine.
- **C11 anonymous structs** are used in `Vec4F32` (both `{x,y,z,w}` and `{r,g,b,a}` views)
  — valid under gcc default.
- **`D_Rect2D` is a macro, not a function** — two reasons, both from C lacking default/named
  args: (1) it INJECTS A DEFAULT (`.color = {{1,1,1,1}}`) that the caller's designated
  initializers override (later `.color = V4F32(...)` wins — C allows re-initializing a
  member; last one wins); (2) NAMED ARGUMENTS on the call site (`.corner_radius = 30` etc.).
  Expansion: `D_Rect2D(a, b, c)` ≡ `D_Rect2D_(a, &(D_RectParams){.color={{1,1,1,1}}, b, c})`.
  The `&&(compound literal)` (C99) is block-scoped + copied eagerly by `D_Rect2D_` (takes
  `D_RectParams *`), so no dangling pointer. `D_Rect2D_` returns `void` in our port — no
  caller needs a handle yet (usage-first); Ryan returns `R_Rect2DInst *` because HE mutates
  instances after push.
- **Frame boundaries: the main loop orchestrates EVERYTHING** (samples_ui_main.c:228-336) —
  `R_BeginFrame/D_BeginFrame/UI_BeginFrame` in, `UI_EndFrame/D_EndFrame/R_EndFrame` out.
  `D_BeginFrame` is nearly empty (`D_EnsureThreadInited`, draw.c:208-212) and does NOT call
  `R_BeginFrame` (the real device work). Same for the per-window pair: the loop calls
  `R_WindowStart` and `R_WindowFinish` DIRECTLY; only `R_WindowSubmit` is hidden under
  `D_Submit` (draw.c:284-287) because that's the draw-owns-the-bucket translation seam.
  Mirror it literally — do NOT hide R_ calls inside D_ wrappers.
- **`-export-dynamic`** = gcc/ld shorthand for `-Wl,--export-dynamic`: puts the executable's
  globals into `.dynsym` so a dlopen'd app.so can bind its undefined `D_*`/`V4F32`/`R2F32P`
  symbols to the host's single copy. Without it app.so dies at runtime:
  `undefined symbol: V4F32`. Verify with `nm -D data/app | grep V4F32` → should show `T V4F32`.
- **gcc `-Wall` initializer gotchas (both hit in C1, Clang doesn't warn)**:
  `-Wmissing-braces` fires on FLAT `{1,1,1,1}` for a union-of-anonymous-structs (`Vec4F32`)
  — must write `{{1,1,1,1}}` (union + inner struct). `-Woverride-init-side-effects` fires
  when the macro's default is a FUNCTION CALL (`V4F32(1,1,1,1)`) that the caller overwrites
  (gcc computes the call, then discards). Fix: default = pure brace initializer
  `{{1,1,1,1}}`, call sites keep `V4F32(...)`. Zero warnings on gcc -Wall.

---

## 5. Current file state (as of last read)

```
src/
base/base_core.h            # DONE: types, Corner, array/memory wrappers, AlignPow2/AlignOf,
                              #   Min/Max, Clamp, KB/MB/GB/TB, DeferLoop (user's bool-flag
                              #   spelling, §8 D.1). NO vec types — they're in base_math.h.
  base/base_math.h            # DONE: Vec2F32/Vec4F32/Rng2F32 DEFINED HERE, plus helpers
                              #   V2F32/V4F32, Vec2F32Add/AddF32/Sub/SubF32/Abs/Length,
                              #   Vec4F32Add/Scale (Vec4 helpers, for the blend),
                              #   R2F32P (added for C1 — user's spelling, not Rng2F32P),
                              #   Rng2F32Intersect (added for C2 — RAW max/min, no emptiness
                              #   check; DEVATION: lives in base_math per Ryan's
                              #   Intersection2F32, not draw-internal, §8 D.1)
  base/base_math.c            # DONE: one-liner impls of the above + R2F32P body +
                              #   Rng2F32Intersect body (Max/Max/Min/Min on x0/y0/x1/y1)
  base/base_arena.h           # DONE: Arena + Temp, arena API (deviation: zero-by-default push, §6.9)
  base/base_arena.c           # DONE: ~50 lines, backed by OS_Reserve/Commit/Release (§8 Step A)
  linux_main.c                # DONE (§8 Step C + D.1): 5 OS functions at bottom (HandleFromPointer,
                              #   Reserve=calloc, Commit=no-op, Release=free, PresentPixels=XImage)
                              #   + user's TODO marker "move these OS functions to os layer"
                              #   (Step D.5). FRAME LOOP IS RYAN'S SHAPE (§8 D.1): R_BeginFrame →
                              #   D_BeginFrame → D_BucketMake + D_BucketScope(arena, bucket) →
                              #   D_Submit → R_WindowFinish → D_EndFrame → R_EndFrame.
                              #   D_BeginFrame/D_EndFrame CALLED (not skipped). Includes "draw/draw_core.c".
                              #   BUILDS + RUNS: same pixels as 394aea8.
  os/os_core.h                # DONE (locked; declares OS_Handle, Reserve/Commit/Release, PresentPixels)
  renderer/renderer.h         # DONE (locked; LEAN — includes base_core.h + base_math.h + os_core.h,
                              #   NO arena include — the impl .c self-includes it). UNTOUCHED by D.1.
  renderer/software_renderer.h# mostly empty (just #includes renderer.h)
  renderer/software_renderer.c# DONE (§8 Step B): UNTOUCHED by D.1. Rasterizer complete: SDF rounded
                              #   rects + softness + border rings + src-over blend + 0xAARRGGBB pack.
                              #   Impl-private Vec4F32FromPacked/PackedFromVec4F32 live here.
  app.h / app.c               # DONE (Step D.1 C1 + C2): `void app_update_and_render(D_Bucket *, i32 w, i32 h)`.
                              #   3 test rects speak ONLY D_Rect2D with R2F32P + V4F32 literals.
                              #   C2 PROOF LANDED: panel wrapped in D_PushTransparency(0.5f)/
                              #   D_PopTransparency(); box wrapped in D_PushClipRect(panel_rect)/
                              #   D_PopClipRect() — box visibly chopped at 500×500 (see §7).
  draw/draw_core.h            # DONE (Step D.1 C1, commit 5c65d48): D_ layer header (USER RENAMED
                              #   vs plan's draw.h, mirrors ui_core.h/renderer_core.h). HAS: D_Bucket
                              #   (rects+count+rect_capacity), D_RectParams (4-name unions), D_CTX
                              #   (active_bucket/active_arena + clip/transparency stack fields —
                              #   fields reserved for C2), extern d_ctx, D_BucketMake/D_PushBucket/
                              #   D_PopBucket/D_BucketScope(arena,bucket), D_Rect2D_ + D_Rect2D macro
                              #   (default `.color = {{1,1,1,1}}` DOUBLE braces — see §4 for why),
                              #   D_BeginFrame/D_EndFrame/D_Submit((void) params).
                              #   C2 (2026-08-13): CLIP + TRANSPARENCY SECTIONS landed — D_PushClipRect/
                              #   D_PopClipRect/D_TopClipRect + D_PushTransparency/D_PopTransparency/
                              #   D_TopTransparency external decls (must be non-static for app.so
                              #   -export-dynamic binding) + stack caps (16/16, lines 9-10).
  draw/draw_core.c            # DONE (Step D.1 C1): d_ctx global; D_BucketMake sets rect_capacity=256
                              #   EXPLICITLY (arena zeroes); D_PushBucket(arena, bucket) sets ctx;
                              #   D_Rect2D_ pushes instance WITH the bake (clip intersect + cull +
                              #   alpha multiply, C2); D_BeginFrame resets the
                              #   two stack tops; D_Submit → R_WindowSubmit(rects, rect_count).
                              #   Compiled INTO THE PLATFORM TU ONLY (hot-reload wrinkle, §8 D.1).
                              #   C2 (2026-08-13): clip push/pop/top + transparency push/pop/top implemented;
                              #   the BAKE in D_Rect2D_ intersects + culls + multiplies local color.a.
                              #   REVIEW CATCHES FIXED: D_TopClipRect identity guard on empty stack
                              #   (R2F32P(-1e30f…) — NOT FLT_MIN, which is a tiny positive); cap asserts;
                              #   pop clamps. See §7 for the accepted "styled clip" deviation.
```

### Locked interfaces

`src/os/os_core.h` — the OS boundary (the only things renderer may borrow from OS):
```c
typedef struct OS_Handle OS_Handle;
struct OS_Handle { u64 u64[1]; };

OS_Handle OS_HandleFromPointer(void *p);
void *OS_Reserve(u64 bytes);           // give the renderer virtual memory (calloc for now)
void   OS_Commit(void *ptr, u64 bytes);// make reserved pages real (no-op with calloc)
void   OS_Release(void *ptr, u64 bytes);// free(ptr) today; // TODO(mmap): munmap(ptr, bytes)
void   OS_PresentPixels(OS_Handle window, void *pixels, i32 width, i32 height);
```

`src/renderer/renderer.h` — the contract (no pixels, no backbuffer):
```c
typedef union R_Handle R_Handle;
union R_Handle { u64 u64[4]; };

typedef struct R_Rect2DInst R_Rect2DInst;
struct R_Rect2DInst {
    Rng2F32  dst_rect;
    Vec4F32  colors[Corner_COUNT];     // one per corner (gradient later; all equal now)
    f32      corner_radii[Corner_COUNT];
    f32      softness;                 // the "fuzzy edge" amount
    f32      border_thickness;         // >0 → draw outline instead of fill
};

R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height);
void     R_WindowUnequip(OS_Handle window, R_Handle equip);
void     R_BeginFrame(void);
void     R_EndFrame(void);
void     R_WindowStart(R_Handle equip, i32 width, i32 height);   // resolution change / resize
void     R_WindowSubmit(R_Handle equip, R_Rect2DInst *rects, i32 rect_count);
void     R_WindowFinish(R_Handle equip);
```

`src/app.h` / `app.c` — app describes rects, never touches pixels:
```c
void app_update_and_render(D_Bucket *bucket, i32 width, i32 height);
```
Current scene (`app.c`): 3 `D_Rect2D` calls — rect 0 = full-screen dark background; rect 1 =
big rounded fuzzy orange panel (corner_radius 30, softness 2); rect 2 = small white outlined
box (border_thickness 4, corner 10). Colors via `V4F32(...)`, rects via `R2F32P(...)`.

---

## 6. Decisions locked

1. **Follow Ryan's `ui → draw → render` layering.** No render-command enum; typed instance
   structs in typed batches/buckets.
2. **Software renderer first**, then later a **GPU backend behind the same `renderer.h`**.
3. **Equip-style render API** — renderer owns its framebuffer; contract stays backend-agnostic.
4. **Pixels owned by the renderer** (Ryan-real). OS loans only window identity + memory;
   present is backend-internal (software: `OS_PresentPixels`).
5. **One state struct, no loose statics** — future-proof for multi-window (per-window
   equip structs + handles) and multithreading (device global + mutex, per-thread
   `_Thread_local` contexts, Ryan's `per_thread D_TCTX *d_thread_ctx` pattern, `draw.c:9-194`).
6. **Arena: minimal single-block for now** (no chaining/paging yet) — porting decision, see §8.
7. **`app_update_and_render` keeps `(rects, max_rects, w, h)`** (option "A"): caller hands a
   fixed-capacity array pulled from the arena per frame (e.g. 256). Growable-batch trick
   (`R_BatchListPush`) comes later with the draw layer. **SUPERSEDED by Step D.1
   (2026-08-11): signature becomes `void app_update_and_render(D_Bucket *, i32 w, i32 h)`;
   DONE in C1 (5c65d48, 2026-08-12).**
8. **NO auto-clear in the renderer.** `R_WindowFinish` only draws what's submitted. The
   full-screen background rect is explicit (rect 0). Rationale: if we cleared, a broken/missing
   UI element would be indistinguishable from the clear backdrop. Every pixel on screen is
   accountable to a rect we pushed.
9. **`ArenaPush` ZEROES by default** (deviation from Ryan). `ArenaPushNonZero` is the raw
   bump. Why: `ArenaClear` is a pos-reset, not a memset, so zeroing on push is what makes
   per-frame scratch deterministic — and in dev builds, zeroed memory is easier to debug
   than stale garbage. Cost: every push pays a memset (fine now). **Revisit when porting
   `draw.c`**: Ryan's `ArenaPush` means "raw" and hot batch loops expect it — flip semantics
   then (fast path `PushArrayNoZero`, zeroing opt-in) or keep and translate carefully.
10. **Build flags split** (2026-08-11): `BUILD_INTERNAL` = debug-only (asserts via
    `base_core.h`, dlfcn/err.h includes) vs `BUILD_HOT_RELOAD` = the dlopen(`app.so`) path in
    `linux_main.c`. Both in `compile_flags.txt`, so `build.sh` feeds both to app.so AND the
    platform build — the hot-reload branch compiles only when the flag is present; the
    `#else` branch is the static call for release.

---

## 7. Current WIP problems to fix before continuing

**Step D.1 C1 DONE (2026-08-12, commit 5c65d48 "draw layer").** Everything is landed and
green: `draw_core.h` + `draw_core.c`, `DeferLoop` (da19ce1), `R2F32P`, app.h/app.c rewrite,
Ryan-shaped loop, `-export-dynamic` in build.sh. Definition of done MET: same pixels as
394aea8, app.c only speaks `D_Rect2D` — the seam landed. Design question locked: **bake at
record time** (option A) — `D_Rect2D_` bakes clip intersection + alpha multiply into the
instance, so `renderer.h` and the rasterizer stay untouched.

**Step D.1 C2 DONE (2026-08-13).** Clip + transparency + bake all landed: `D_TopClipRect`
returns an identity rect on an empty stack (`R2F32P(-1e30f, -1e30f, 1e30f, 1e30f)` — NOT
`FLT_MIN`, which is a tiny positive, not a large negative), `D_PushClipRect`/
`D_PushTransparency` cap-assert, `D_PopClipRect`/`D_PopTransparency` clamp at 0, and the
bake in `D_Rect2D_` intersects dst_rect + culls before `rect_count++` and multiplies a
LOCAL `color.a` by `D_TopTransparency()`. app.c proof visible: box clipped to the panel
bounds (its right/bottom chopped at 500×500) and panel at 0.5 alpha over the dark bg.
Zero warnings. **ACCEPTED DEVIATION (user decision):** baking modifies geometry, so the
clipped shape KEEPS its own radius/softness/border at the newly created cut edges — the
white box shows a rounded border at the clip line instead of a hard 90° scissor cut. This
is a known artifact of the bake (vs Ryan's scissor, which is always a hard rectangular
cut). Kept deliberately; proper scissor clipping without geometry baking is D.2's
convergence target (batch_group->params.clip, root_basic draw.c:333).

---

## 8. Locked plan — next work

### Step A. Finish the arena (minimal, Ryan-shaped) — **DONE**

1. `base_core.h` `TB` macro fixed: `#define TB(X) ((u64)1024 * (u64)GB(X))`.
   Names kept (`KB/MB/GB/TB`); shadowing not a live problem.
2. **`src/base/base_arena.h`** — final API (with deviations, §6.9):
   ```c
   typedef struct Arena Arena;
   struct Arena {
       Arena *current;   // self-ref; future: chain head ("which block am I in")
       u64 offset;       // current bump offset          (was: pos)
       u64 commited;     // committed offset             (typo; should be "committed")
       u64 reserved;     // total reserved size
   };

   Arena *ArenaAlloc(u64 reserve_size, u64 commit_size);
   void   ArenaRelease(Arena *arena);
   void  *ArenaPush(Arena *arena, u64 size, u64 align);        // ZEROES by default
   void  *ArenaPushNonZero(Arena *arena, u64 size, u64 align); // raw bump (Ryan's ArenaPush)
   u64    ArenaOffset(Arena *arena);                           // (was: ArenaPos)
   void   ArenaPopTo(Arena *arena, u64 offset);
   void   ArenaClear(Arena *arena);                            // = reset offset to sizeof(Arena)

   typedef struct { Arena *arena; u64 original_offset; } Temp;
   Temp   TempBegin(Arena *arena);
   void   TempEnd(Temp temp);                                  // by value, Ryan-style

   #define PushArray(a, T, c) (T *)ArenaPush((a), sizeof(T) * (c), AlignOf(T))
   ```
   Caller contract: `commit_size <= reserve_size` (unchecked, by convention).
3. **`src/base/base_arena.c`** (~55 lines):
   - `ArenaAlloc`: FIXED 2026-08-11 — sizes are adjusted FIRST:
     `reserve_size = AlignPow2(sizeof(Arena) + reserve_size, AlignOf(Arena))` (same for
     `commit_size`), then `OS_Reserve` + `OS_Commit`, header filled
     `{ current = itself, offset = sizeof(Arena), commited, reserved }`. Without the
     `sizeof(Arena) +`, the header eats into the payload (`AlignPow2(40, 8)` = 40, but
     32-byte header + 40-byte struct = 72 > 40). Callers now pass *payload* sizes.
   - `ArenaPushNonZero`: `offset = AlignPow2(arena->offset, align); result = (u8*)arena + offset;
     arena->offset = offset + size;` (no commit branch, no chain — marker comments dropped,
     re-add in Step D).
   - `ArenaPush` = `ArenaPushNonZero` + `MemoryZero` (user decision, see §6.9).
   - `ArenaClear` = `ArenaPopTo(a, sizeof(Arena))` (clamped at `sizeof(Arena)`).
   - `ArenaRelease` is **REAL**: `OS_Release((void *)arena, arena->reserved)` — the
     `OS_Release` primitive was added to `os_core.h` for this (munmap-ready signature).
   - Imports `os_core.h` (arena is backed by OS memory, exactly like Ryan
     `base_arena.c:35-37`). With the `calloc`-based `OS_Reserve`, "commit" is a no-op, but the
     code path is identical to Ryan's, so when `OS_Reserve` becomes real mmap reserve/commit,
     the arena doesn't change.

4. Note: arena's real payoff in this codebase = per-frame scratch: clear wholesale each
   frame (pos-reset, no memset — which is why pushes zero), no per-item frees; later hosts
   the D_ layer buckets + UI temp data.

### Step B. Real `software_renderer.c` bodies — **DONE (2026-08-11)**

DONE:
- Per-window struct `R_SoftwareWindow { OS_Handle window; Arena *arena; u32 *pixels;
  i32 width, height; R_Rect2DInst *rects; i32 rect_count; }`. Carries its OWN arena
  (interior pointer — `ArenaRelease` needs the block base). Pixel buffer stays
  `OS_Reserve`d, NOT arena-backed.
- `R_WindowEquip`: equip struct = `ArenaAlloc(sizeof(R_SoftwareWindow), …)` + `PushStruct`
  (user decision: arena, not `OS_Reserve`); pixel buffer = `OS_Reserve`/`OS_Commit` with
  `(u64)width * (u64)height * sizeof(u32)` — cast each operand BEFORE multiplying (i32
  overflow); `handle.u64[0] = (u64)eqp`. NOTE: still lacks `Assert(pixels != NULL)`
  (`// TODO(reserve)` in §9).
- `R_WindowUnequip`: `OS_Release(eqp->pixels, …)` + `ArenaRelease(eqp->arena)` — real, no
  leaks. (Unused `window` param fine, §4.)
- `R_WindowStart`: release old → reserve/commit new → `Assert(pixels != NULL)` → store
  `pixels/width/height` — use-after-free fixed. User's own comment in code (lines 66-68):
  releases OLD before reserving NEW; reserve-first is the safer habit (cosmetic,
  `// TODO(reserve-first)` in §9).
- `R_WindowSubmit`: stores `rects` + `rect_count` — borrowed pointer, valid only until the
  caller's next `ArenaClear`; Finish must consume it in the same frame (the contract).
- Self-include layering LOCKED: `software_renderer.c:3` = `#include
  "../base/base_arena.h"`; `renderer.h` stays lean (only base_core.h + os_core.h).

RASTERIZER — COMPLETE (all 7 steps of the plan, in `R_WindowFinish`):
1. Per-rect consts: `half`/`center` from `dst_rect` min/max (V2F32), `color = colors[0]`,
   `radius = corner_radii[0]` (all 4 equal today, `// TODO(gradient)`), `softness`,
   `border_thickness`.
2. Pixel bounds: integer `dst_rect` clamped to `[0, width)` × `[0, height)`; skip rect if
   empty (off-screen guard).
3. Per pixel: `p = (x + 0.5, y + 0.5) - center` (pixel CENTER). Then
   `q = abs(p) - half + radius` and the SDF:
   `d = length(max(q, 0)) + min(max(q.x, q.y), 0) - radius` (Inigo Quilez `sdRoundBox`).
   d < 0 = inside; |d| = pixel-distance to the edge.
4. Coverage: `cover = Clamp(0.5f - d / softness, 0.0f, 1.0f)` (softness = 2 on the orange
   panel — d=0 → 0.5 translucent edge, d=-1 → 1 solid). If `softness <= 0`: hard edge,
   `d < 0 ? 1 : 0`.
5. Border ring (`border_thickness > 0`, outlined box = 4): `inner_half = half -
   border_thickness`, `inner_radius = Max(radius - border_thickness, 0)`, then the SAME
   SDF with `q_inner = abs(p) - inner_half + inner_radius` → `d_inner`, and
   `cover_inner = (d_inner < 0) ? 1.0f : 0.0f` (HARD edge — fuzzy outside, hard inside),
   `cover -= cover_inner`.
6. Blend & pack: buffer is opaque, so src-over per channel
   `out = color * src_a + dst * (1 - src_a)` with `src_a = cover * color.a`, done with the
   new Vec4 helpers (`Vec4F32Add`/`Vec4F32Scale` — added to `base_math.h`/`.c` for this).
   Impl-private `Vec4F32FromPacked`/`PackedFromVec4F32` at the top of the file: pack
   `0xAARRGGBB` u32 with 0xFF alpha, decode sets `.a = 1.0f`, both Clamp before the final
   u32 cast. Write via a `u32 *pixel` pointer per pixel.
7. `R_BeginFrame`/`R_EndFrame`: empty `{}` no-ops (TODO later).

Review catches from this session (worth remembering):
- `&` binds LOOSER than `>>` in C: `packed & 0x00FF0000 >> 16` = `packed & 0xFF`. Must
  parenthesize: `(packed >> 16) & 0xFF`.
- Don't forget the `/ 255.0f` on decode AND the missing write-back AND clamping before
  `(u32)` casts — all three were found by review, not by the compiler.
- Trailing plan comment + `// TODO: terminar essa bosta` deleted. User left a study TODO
  in the loop (lines 135-137: "estudar melhor essa etapa de rasterization") — see §9.

Status: **complete and verified** — the full pipeline renders on screen (Step C's
definition of done met; commit `394aea8`).

### Step C. Finish `linux_main.c` (OS impls + wiring) — **DONE (2026-08-11)**

All 4 chunks landed (each ended in a green build):

- **Chunk 1**: `OS_HandleFromPointer` (pointer into `u64[0]`), `OS_Reserve` (`calloc(1,
  bytes)`, `// TODO(mmap)`), `OS_Commit` (no-op), `OS_Release` (`free(ptr)`, munmap-ready
  signature) — at the bottom of `linux_main.c` with the user's own `// TODO: move these
  OS functions to os layer` marker (Step D.5). `OS_PresentPixels` = old `blit_backbuffer`
  body; uses the `pixels`/`width`/`height` params, decodes `(PlatformWindow *)window.u64[0]`.
  `GC gc` added to `PlatformWindow`, `create_gc` moved above `create_window`; user
  consolidated the old backbuffer into `PlatformWindow` (then deleted it in chunk 3);
  `#include <stdlib.h>` hoisted out of the `BUILD_INTERNAL` guard.
- **Chunk 2**: `-lm` added to `build.sh` (libm for `sqrtf`/`fabsf`/`floorf`/`ceilf`);
  `.c` includes added after `#include "app.c"`: `base/base_math.c`, `base/base_arena.c`,
  `renderer/software_renderer.c` (single TU). Learned: the build passes WITHOUT them
  because the linker only resolves *referenced* symbols — they become mandatory the moment
  the loop calls the renderer API.
- **Chunk 3**: dead path deleted (`resize_backbuffer`/`blit_backbuffer`/`PlatformWindow.pixels`).
  `main()`: `Arena *frame_arena = ArenaAlloc(MB(1), MB(1));` +
  `R_WindowEquip(OS_HandleFromPointer(&window), width, height)`. Per frame:
  `ArenaClear` → `PushArray(frame_arena, R_Rect2DInst, 256)` → `app_update_and_render`
  (count CAPTURED now) → `R_BeginFrame → R_WindowSubmit → R_WindowFinish → R_EndFrame`.
- **Chunk 4**: `ConfigureNotify` → `R_WindowStart(eqp, xce.width, xce.height)` (user's own
  `// TODO: maybe windowstart isn't the best name` comment; decision: keep the name, §4).

User decisions during this session:
- Hot-reload guard renamed to `#ifdef BUILD_HOT_RELOAD` and the flag added to
  `compile_flags.txt` (separate from `BUILD_INTERNAL`; see §6.10).
- `R_WindowStart` name KEPT (see §4).

Definition of done MET: the window shows the rounded, fuzzy orange panel and the outlined
box; rescaling on resize works. Commit `394aea8` "softare rasterizer working with rects".

### Step D.1. `draw/` layer — **C1 DONE (5c65d48); C2 DONE (2026-08-13) — bake + proof landed, see §7**

**Goal**: authoring layer. `app.c` stops hand-filling `R_Rect2DInst` fields and calls
`D_Rect2D`. `renderer.h` + the rasterizer stay UNTOUCHED.

**Design decisions (locked)**:
- **Bake at record time (option A)**: `D_Rect2D_` intersects dst_rect with the top clip
  rect and multiplies `color.a` by the top transparency BEFORE pushing the instance. The
  renderer never knows a clip/transparency existed. Why: a GPU backend can't read our CPU
  stacks, so baked instances are the portable shape; per-state rebatching (Ryan
  `draw.c:325-345` attaches a stack-generation to the instance) is Step D.2's pass/batch
  work. Consequence: "restore-only" transparency (Ryan's
  `R_Transparency_Blend_Multiply_Repair`) is impossible — fine for now. Consequence 2
  (ACCEPTED, §7): baked clips are "styled" — the truncated shape keeps its own
  radius/softness/border at the cut edges, not a hard scissor cut; proper scissor clipping
  (geometry untouched, cut in screen space) is D.2's convergence target.
- **No textures, no passes/batches yet**: our `D_Bucket` = one `R_Rect2DInst` array,
  fixed cap (256), arena-backed, growable later (D.2).
- **No transform**: `D_PushTransform`/`D_TopTransform` deferred — rect→quad needs
  rasterizer work (`// TODO(transform)`).
- **`D_RectParams`** (subset of Ryan's `draw.h:265`, minus texture/src):
  ```c
  typedef struct D_RectParams D_RectParams;
  struct D_RectParams {
      Vec4F32 color;
      union { f32 corner_radius; f32 corner; f32 radius; f32 r; };
      union { f32 border_thickness; f32 border; f32 thickness; f32 t; };
      union { f32 softness; f32 soft; f32 s; };
  };
  ```
- **App signature changes**: `void app_update_and_render(D_Bucket *bucket, i32 width, i32
  height)` (was `(rects, max_rects, w, h) → count`; the count now lives in the bucket, so
  return becomes void — §6.7 superseded). Hot reload needs no ABI work: the loop dlsym's
  `app_update_and_render` and rebuilds app.so + platform together.
- **HOT-RELOAD WRINKLE**: `D_*` state (the `D_CTX` global) must exist ONCE. If app.so
  compiled its own `draw_core.c` we'd get TWO `D_CTX` globals — app.so's `D_Rect2D` would write
  into its own never-inited context (broken: wrong bucket). Solution: `draw_core.c` compiles
  ONLY into the platform TU; `build.sh` adds `-export-dynamic` to the platform line so
  app.so's undefined `D_*`/`V4F32`/`R2F32P` symbols bind to the host's copies at dlopen
  (classic hot-reload shape — verified `nm -D data/app`). app.so keeps compiling just `app.c`.

**New/changed files** (all C1-landed 2026-08-12, commit `5c65d48`):
- `src/draw/draw_core.h` (new, COMMENTED LANDED — USER RENAMED from the plan's `draw.h`;
  mirrors `ui_core.h`/`render_core.h`; bucket field = `rect_capacity`): `D_CTX` (plain
  global now; per_thread later, §6.5), `D_Bucket`, `D_RectParams`, stack caps
  (`D_MAX_CLIP_RECTS` 16 / `D_MAX_TRANSPARENCY_STACK` 16). Contains: `extern D_CTX d_ctx`
  (+ user's `// TODO: figure out how to make this not global`), `D_BucketMake` / `D_PushBucket(Arena*,
  D_Bucket*)` / `D_PopBucket`, `D_BucketScope(arena, bucket)` = `DeferLoop(D_PushBucket(...),
  D_PopBucket())`, `D_Rect2D_` + macro:
  ```c
  #define D_Rect2D(rect, ...) D_Rect2D_((rect), &(D_RectParams){.color = {{1, 1, 1, 1}}, __VA_ARGS__})
  ```
  (for why `{{1,1,1,1}}` double braces and `V4F32` at call sites, see §4), and
  `D_BeginFrame`/`D_EndFrame`/`D_Submit` with `(void)`. Includes base_arena.h + base_core.h +
  base_math.h + renderer.h.
- `src/draw/draw_core.c` (new, compiled INTO THE PLATFORM TU ONLY — else two `d_ctx` globals);
  user RENAMED vs plan's `draw.c` to match the header (draw_core.h → draw_core.c, consistent
  with base_* convention). Bodies: `D_CTX d_ctx = {};` (+ TODO not global), `D_BucketMake`
  (PushStruct + PushArray 256 — arena zeroes, so SET `rect_capacity` explicitly; also sets
  `rect_count = 0`), `D_PushBucket(arena, bucket)` (sets active_arena + active_bucket),
  `D_PopBucket` (NULLs active_bucket), `D_Rect2D_` (pushes a raw instance, no state read yet —
  bake in C2; `// TODO: support per-corner colors/radii`), `D_BeginFrame` (resets the two stack
  tops to 0), `D_EndFrame` (empty), `D_Submit(eqp, bucket)` → `R_WindowSubmit(eqp,
  bucket->rects, bucket->rect_count)`.
- `src/base/base_core.h`: **DONE (committed da19ce1)** — `DeferLoop(start, end)` present,
  but USER'S OWN SPELLING (not Ryan's `for (i32 _i_ ...)` form, `base_core.h:257`):
  `for (bool _defer_loop_flag = ((start), true); _defer_loop_flag; _defer_loop_flag =
  ((end), false))` — start runs once, body once, end runs on normal exit AND `continue`,
  not on `break`/`return` (same semantics as Ryan's). Keep the user's spelling.
- `src/base/base_math.h/.c`: `Rng2F32 R2F32P(f32 x0, f32 y0, f32 x1, f32 y1)` — user's
  spelling (plan said `Rng2F32P`; user chose `R2F32P`, matches Ryan's constructor name;
  body fills fields, not `(Rng2F32){{...}}` cast — both fine). First use: the app's `D_Rect2D`
  rect literals.
- `src/app.h/app.c`: `void app_update_and_render(D_Bucket *bucket, i32 width, i32 height)`;
  the 3 test rects are 3 `D_Rect2D` calls (background `.color`, panel
  `.radius = 30.0f, .soft = 2.0f`, box `.radius = 10.0f, .soft = 1.0f, .thickness = 4.0f`).
  User kept `.soft`/`.thickness`/`.radius` union names. `app.h` now includes `draw/draw_core.h`.
- `src/linux_main.c`: frame loop is Ryan's shape (LINES AS COMMITTED):
  ```c
  R_BeginFrame(); D_BeginFrame();
  D_Bucket *bucket = D_BucketMake(frame_arena);
  D_BucketScope(frame_arena, bucket) {
  #ifdef BUILD_HOT_RELOAD
      if (app.update_and_render) app.update_and_render(bucket, window.width, window.height);
  #else
      app_update_and_render(bucket, window.width, window.height);
  #endif
  }
  D_Submit(window_equip, bucket);
  R_WindowFinish(window_equip); D_EndFrame(); R_EndFrame();
  ArenaClear(frame_arena);
  ```
  (PushArray(256) + count capture removed.) + `#include "draw/draw_core.c"` in the TU.
- `build.sh`: **`-export-dynamic`** (NOT `-Wl,--export-dynamic`) added to the platform gcc
  line — gcc accepts the bare form; verified `nm -D data/app` shows `V4F32`/`R2F32P`/
  `D_Rect2D_` exported so app.so binds at dlopen.

**Review catches from C1 (worth remembering — see §4 too):**
- The orphan-bucket bug: first draft of `D_BucketScope(arena)` took only the arena and
  `D_PushBucket` internally made a SECOND bucket → app's rects went into the scope-made
  bucket while `D_Submit` got the empty outer one (blank screen). Fix = Ryan's
  `D_BucketScope(arena, bucket)` + `D_PushBucket(Arena *, D_Bucket *)`. ALWAYS pass the
  already-made bucket.
- `D_Rect2D_` must take `D_RectParams *` (macro passes `&(compound literal)`), not by value.
- runtime crash `app.so: undefined symbol: V4F32` = missing `-export-dynamic` (accounted in
  build.sh). app.c extra includes: don't re-include base_math/draw_core redundantly if
  app.h already pulls them (harmless, guards are fine).
- `-Woverride-init-side-effects` (gcc -Wall): a function-call initializer (e.g. `V4F32(...)`)
  in the macro default that gets OVERWRITTEN by the caller's `.color = V4F32(...)` warns. Fix:
  default must be a brace initializer with no side effects — `{{1,1,1,1}}` (see §4).
- `-Wmissing-braces` (gcc -Wall): flat `{1,1,1,1}` on a union-of-anonymous-structs
  (`Vec4F32`) warns under -Wall; `{{1,1,1,1}}` (union + inner struct braces) is clean.
  Ryan's `{1,1,1,1}` only survives because his Vec4F32's first member is also a struct — but
  our unions warn. Use double braces OR `V4F32(...)` at call sites. (Clang doesn't warn;
  gcc -Wall does.)

**Chunks** (each ends green; reworked 2026-08-11 per the usage-first rule in §2 — no
standalone "helpers-only" chunk; each helper is written inside the chunk that first uses it):
- **C1 (DONE — 2026-08-12, commit 5c65d48 "draw layer")**: `draw_core.h` + `draw_core.c`
  (ctx + bucket + scope + begin/end + submit + `D_Rect2D_` pushing raw — bake comes in C2)
  + `DeferLoop` in base_core.h (**DONE**, da19ce1) + `R2F32P` in base_math.h/.c + app.h/app.c
  rewrite + linux_main Ryan loop + build.sh `-export-dynamic`. Definition of done MET:
  SAME pixels as commit 394aea8, app.c only speaks `D_Rect2D` — the seam landed. ZERO warnings.
- **C2 (DONE — 2026-08-13)**: clip + transparency stacks + bake. `Rng2F32Intersect` in
  base_math (DEVATION — user chose base_math over draw_core.c by matching Ryan's
  `Intersection2F32` at root_basic `base_math.c:835`; cross-layer consumers in
  `ui/ui_draw.c:168` + `ui/ui_core.c:1598` justify it; the draw-side emptiness/cull check
  stays in `D_Rect2D_`), `D_PushClipRect`/`D_PopClipRect`/`D_TopClipRect` + the
  transparency trio (`D_PushTransparency`/`D_PopTransparency`/`D_TopTransparency`) external
  decls + SECTION comment blocks in draw_core.h, and the bodies in draw_core.c. The **bake
  in `D_Rect2D_`** guards `clip_rect_top > 0`, intersects via `Rng2F32Intersect(rect,
  D_TopClipRect())`, `return`s (culls) when `x0 >= x1 || y0 >= y1` BEFORE `rect_count++`,
  and multiplies a LOCAL `color.a` by `D_TopTransparency()`. All 4 review fixes landed:
  `D_TopClipRect` identity guard on empty stack (`R2F32P(-1e30f, -1e30f, 1e30f, 1e30f)`),
  cap asserts, pop clamps. **Definition of done MET (visible proof in app.c)**: `D_Rect2D`
  for the panel is wrapped in `D_PushTransparency(0.5f)`/`D_PopTransparency()` (panel
  half-faded over the dark bg) and the white box in `D_PushClipRect(panel_rect)`/
  `D_PopClipRect()` — at the default 500×500 window the box (250,250)→(500,450) intersects
  the panel (100,100)→(400,400) to (250,250)→(400,400), so the box's right half and bottom
  are visibly cut. NOTE: the proof is size-dependent (resize bigger than ~600×550 → box
  fits fully inside the panel → clip no longer visible). Sanity held: the bake with an
  empty/identity stack is a no-op. ACCEPTED DEVIATION: bake yields "styled" clips, see §7.

Then (renumbered, still future):

1. **Growable-batch trick** (`R_BatchListPush`, `render_core.c:86-124`) so arrays grow in an
   arena instead of fixed caps; passes/batches land here too.
2. **`ui/` layer port** — `ui_draw.c` in `root_basic` is already written against `D_*`;
   wire it once the draw layer exists.
3. **Hardware backend** behind the same `renderer.h` — swap implementation, keep contract.
4. **OS/platform abstraction** — eventually ditch the raw `linux_main.c` approach for a real
   `os/` layer (window, events, input, memory, presentation), mirroring
   `root_basic/code/os/`. This is exactly what the software renderer's needs
   (`OS_Reserve/Commit`, `OS_Handle`, `OS_PresentPixels`) were designed to force.
5. **Arena upgrades when `OS_Reserve` becomes real mmap reserve/commit:** activate the lazy
   page-commit branch (`current->cmt < pos_pst`, `base_arena.c:129-139`), arena chaining
   (`base_arena.c:104-127`), `OS_Release`/`ArenaRelease`, and eventually
   `_Thread_local` per-thread scratch arenas (`ThreadCtx.scratch_arenas`, `base_thread_ctx.c`)
   + `ScratchBegin/End` vs persistent arena conflicts.

---

## 9. Collected TODOs from the session

- `// TODO(arena)`: rects come from `PushArray(frame_arena, …)` per frame (was a stack array).
- `// TODO(chain)`: single-block arena → linked-block chaining (marker dropped from
  `ArenaPushNonZero`; re-add when upgrading).
- `// TODO(paging)`: commit-tracking branch in `ArenaPush` (marker dropped, see above).
- `// TODO(OS_Release)`: **DONE — all three layers**: declared in `os_core.h`,
  used by `ArenaRelease` in `base_arena.c`, implemented in `linux_main.c` (`free(ptr)`).
- `// TODO(renderer)`: **DONE** — `software_renderer.c` self-includes `base_arena.h`
  (line 3); renderer.h stays lean; compiles clean.
- `// TODO(renderer)`: **DONE** — `R_WindowStart` stores the new buffer; `Assert` added.
- `// TODO(rasterizer)`: **DONE** — `R_WindowFinish` per-pixel SDF loop complete (Steps 1-7
  in §8 Step B); verified on screen (commit 394aea8).
- `// TODO(OS_layer)`: user's own marker at linux_main.c:221 ("move these OS functions to
  os layer as platform specific stuff") — that's Step D.5.
- `// TODO(reserve)`: `R_WindowEquip` lacks `Assert(pixels != NULL)` (add to match
  `R_WindowStart`); NULL = failure, calloc semantics — fatal, no graceful path.
- `// TODO(reserve-first)`: `R_WindowStart` releases OLD pixels before reserving NEW
  (user's own comment, lines 66-68); reserve-first is the safer habit.
- `// TODO(mmap)`: `OS_Reserve`/`OS_Commit`/`OS_Release` become real mmap reserve/commit/
  munmap instead of calloc/free.
- `// TODO(gradient)`: per-corner color lerp in the renderer (uses `colors[0]` today).
- `// TODO(transform)`: `D_PushTransform`/`D_TopTransform` deferred — rect→quad needs
  rasterizer work; D_Bucket is a rect array (no transforms baked yet).
- `// TODO(C2)`: **DONE (2026-08-13)** — bake in `D_Rect2D_` (guard `clip_rect_top > 0`,
  intersect via `Rng2F32Intersect`, cull `return` before `rect_count++`); alpha multiply by
  transparency top landed with C2.
- `// TODO(C2)`: **DONE (2026-08-13)** — `D_TopClipRect` empty-stack identity guard
  `R2F32P(-1e30f, -1e30f, 1e30f, 1e30f)` (NOT `FLT_MIN` — that's a tiny positive).
- `// TODO(C2)`: **DONE (2026-08-13)** — `D_PushClipRect` `Assert(top < D_MAX_CLIP_RECTS)`;
  `D_PopClipRect` clamps at 0.
- `// TODO(C2b)`: **DONE (2026-08-13)** — transparency stack: `D_PushTransparency(f32)` /
  `D_PopTransparency` / `f32 D_TopTransparency` (empty stack → `1.0f`, a multiplier; 0
  would zero out every alpha); app.c proof = `D_PushTransparency(0.5f)` around the panel.
- `// TODO(build)`: **DONE** — `-lm` added to `build.sh` platform line (libm for
  `sqrtf`/`fabsf`/`floorf`/`ceilf`).
- `// TODO(hot_reload)`: **DONE (C1)** — `-export-dynamic` on the platform line binds
  app.so's undefined `V4F32`/`R2F32P`/`D_*` at dlopen. Verified `nm -D data/app`.
- `// TODO(macro_default)`: **DONE (C1)** — `D_Rect2D` default is `{{1,1,1,1}}` (double
  braces), NOT `V4F32(1,1,1,1)` (fired `-Woverride-init-side-effects`) and NOT `{1,1,1,1}`
  (fired `-Wmissing-braces`). See §4.
- `// TODO(bucket_scope)`: **DONE (C1)** — `D_BucketScope(arena, bucket)` passes the outer
  bucket; the pre-C1 `D_BucketScope(arena)` orphaned rects into an unsubmitted bucket.
- `// TODO(study)`: user's note in the rasterizer loop (software_renderer.c:135-137,
  "estudar melhor essa etapa de rasterization") — revisit the sdRoundBox math.
- `// TODO: ditch libc` (`<err.h>`, `<stdio.h>`, `<stdlib.h>`, `<string.h>` deps in base/linux).
- Cosmetic: field typo `commited` → `committed` in `struct Arena`.
- `notes.txt` (project root): X11 entrypoint / opaque-handles question, X11 root-window-vs-one
  window question, reference video on X11.

---

## 10. Q&A archive (short answers we landed on)

- **Does Ryan define rendering like my enum-command list?** No. Typed instances + batches +
  passes; backend-agnostic `R_*` API.
- **How does UI use the renderer?** UI → `D_` draw commands → typed `R_*Inst` in arena
  buckets → backend rasterizes (CPU today, GPU later).
- **`R_Handle` why `u64[4]` not `u64[2]`?** 256-bit token, one slot used (pointer); sized so a
  future backend's window/texture/buffer ids fit and the public type never changes. (`OS_Handle`
  is `u64[1]` because OS truly needs only a pointer.)
- **Does `void *pixels` lock us to software?** Yes — that's why it's banned from `renderer.h`;
  renderer owns its framebuffer; present is backend-internal.
- **Why is `D_Rect2D` a macro and not a function?** C has no default/named args. The macro
  injects `.color = {{1,1,1,1}}` (a default) and lets call sites use designated initializers
  as named args; the real work is `D_Rect2D_(rect, D_RectParams *params)`. See §4.
- **What does the `Inst` suffix mean?** "instance" — the concrete copy of a drawable (its
  own rect/color/radius) pushed into a bucket, as opposed to the type/function `R_Rect2D`.
- **Who calls `R_WindowSubmit`?** Nobody directly — the loop calls `D_Submit(bucket)`, which
  wraps `R_WindowSubmit(bucket->rects, count)`. `R_WindowStart`/`R_WindowFinish` DO get
  called directly by the loop (renderer lifecycle); only the submit seam is hidden because
  draw owns the bucket (samples_ui_main.c:329, draw.c:284-287).
- **Do statics break multithreading?** Yes. Ryan: per-window heap structs + handle; one shared
  device global guarded by a mutex; per-thread state in `_Thread_local` contexts.
- **How to allocate rects without malloc?** Arenas (one region wiped per frame). Started now.
- **`AlignPow2`?** Round up to a power-of-two multiple, for alignment.
- **Is the arena just a `void*` block?** No — the `Arena` header lives at the front of the
  same allocation, followed by the bump region.
- **Why does the build pass without the `.c` includes?** The linker only resolves
  *referenced* symbols — with nothing calling `R_WindowEquip`/`ArenaAlloc`/`sqrtf` yet, no
  undefined references exist. The includes become mandatory exactly when the frame loop
  starts calling the renderer.
- **Should `R_WindowStart` be renamed `R_WindowResize`?** It's only a resize in OUR lean
  API; in Ryan's contract Start/Finish bracket a window's frame every frame, and the
  resolution param is how the backend notices resizes. Kept the name; adopted per-frame
  when the draw layer lands (§4).
- **Why does Ryan have no `main()` in the app tree?** `main()` is OS-layer (argv,
  hinstance) and lives in the OS backend; the app TU defines `EntryPoint(CmdLine*)` and
  `BaseMainThreadEntry` bridges them, so the app never sees platform code (§4).
- **Is the rounded border at the clip line intentional?** No — it's a consequence of the
  bake. Geometry is truncated but keeps its radius/softness/border, so the rasterizer
  styles the new cut edges (draw_core.c bake vs Ryan's scissor, which is always a hard
  90° cut). Accepted deviation until D.2's scissor convergence (§7, §8 D.1).
- **Why 1e30 in the empty-clip identity rect, not 1e31?** No magic exponent. The identity
  only needs `Max/Min(x, identity) == x` for every real screen coord, so anything
  comfortably above screen dims and below `FLT_MAX` (~3.4e38) works identically. 1e30
  leaves ~8 orders of headroom below f32 max so it can't overflow if it ever enters
  arithmetic. `FLT_MIN` is wrong for this — it's a tiny positive (~1.17e-38), not a large
  negative.