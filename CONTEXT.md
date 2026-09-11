# CONTEXT.md — HTTP Client: Renderer & UI

> Session memory passed between sessions for a long-running project (not for reading).
> C / Linux / X11 personal HTTP client, a learning project modeled on Ryan Fleury's
> Digital Grove (root_basic/, vendored as reference). Pipeline: software renderer now →
> define OS/platform abstraction → GPU backend behind the same render API.
>
> Last updated: 2026-09-09. D.2 COMPLETE (contract c590352, helpers adc6a6c, finish
> dbb7262/d7e7a4a/ce6d9d4; details §4/§6). **PHASE 6 COMPLETE** (ui_draw + main wiring + UI state mgmt). **KEYWORDS REMOVED** (2026-08-20): `function`/
> `internal_fn`/`inline_function` gone — plain extern functions, single TU. `root_function`/
> `global`/`per_thread`/`local_persist` survive. Trigger: X11 collision (Xlib.h:178
> `int function;` under `#define function static` → parse error; GCC blamed the macro
> DEFINITION site = red herring). **RESTRUCTURE COMPLETE** (2026-08-21):
> 10 steps DONE — single TU build (`gcc src/app/main.c -I src -g -Wall -lX11 -lm -o data/app`),
> hot reload killed, app.c/app.h dead, linux_main.c → src/app/main.c.
> gcc = **15.2.1 (Red Hat)**, default gnu23. Repo types are LOWERCASE (u8..u64/i8..i64/f32/
> f64/b32). `-fsyntax-only -Wall -DBUILD_INTERNAL` clean, zero warnings.

## 1. How we work (RULES — read first)

- **HARD RULE: the assistant NEVER writes code, files, or runs build/editing commands.**
  Non-negotiable, applies in build mode too. Assistant reads/explains/plans/reviews; the
  USER types all code. Assistant says *what* to type, then reviews the user's edit by reading
  files after each step.
- **Usage-first**: write helpers only at the exact moment their first caller lands (no
  plumbing ahead of use).
- **Build**: `build.sh` compiles ONE TU — `gcc src/app/main.c -I src -g -Wall -lX11 -lm
  → `data/app` (`-lm` = libm for sqrtf/fabsf/floorf/ceilf). Every `.c` is `#include`'d into
  main.c (Ryan-style single TU). `compile_flags.txt` = `-g -Wall -DBUILD_INTERNAL
  -Wno-initializer-overrides` (clangd's name for `-Woverride-init`; gcc 15.2.1 silently accepts
  unknown `-Wno-*`, so one flag serves both).
- **Commits**: always a `Co-Authored-By:` trailer; never `git commit --amend` (PRs squash);
  Linear team = `ISP`.

## 2. Architecture (Ryan's layers)

Three layers of typed data + a backend (NOT an enum-of-commands model):

- **ui/** (`root_basic/code/ui/`) — widget tree, hit-testing, hot/active state. Never touches
  rendering; `UI_Draw()` walks boxes depth-first, emits `D_*` calls.
- **draw/** (`D_`) — immediate-mode authoring: `D_Rect2D`, `D_StyledRuns2D`, `D_Push*/D_Pop*/
  D_Top*` stacks (clip/transform/transparency/blend). Each call pushes a typed instance
  (`R_Rect2DInst*`) into an arena "bucket" = pass list of state-grouped batches.
- **render/** (`root_basic/code/render/render_core.h`) — contract: typed insts, R_Batch/PassList,
  R_Handle, R_Tex2D. Backend API: `R_Init`, `R_WindowEquip(OS_Handle)→R_Handle`,
  `R_WindowUnequip`, `R_Tex2DAlloc`, `R_BeginFrame/EndFrame`, `R_WindowStart/Submit/Finish`
  (render_core.h:318-333). One raw backend ships (d3d11); we write the software backend —
  same header, different `.c`.

**Frame loop** (Ryan's shape, samples_ui_main.c:228-336):
```
R_BeginFrame → D_BeginFrame → UI_BeginFrame
  per window: R_WindowStart
              D_BucketMake + D_BucketScope(arena, bucket) { UI_BeginBuild(events, dt)…UI_EndBuild; UI_Draw(); }
              D_Submit(window_r, bucket)
              R_WindowFinish
UI_EndFrame → D_EndFrame → R_EndFrame
```
The loop calls `R_*`/`D_*` lifecycle DIRECTLY; only `R_WindowSubmit` is hidden under
`D_Submit` (draw owns the bucket, draw.c:284-287). Do NOT hide R_ calls inside D_ wrappers.

**Key refs**: `R_Rect2DInst` (render_core.h:75-86), `D_Rect2D` params (draw.h:265),
`R_BatchListPush` growable-batch trick (render_core.c:86-124), `R_D3D11_WindowEquip` per-window
struct (render_d3d11.h:196-225), handle encode/decode (render_d3d11.c:89-101), swapchain
equip/start/finish (render_d3d11.c:585-646, 782-803, 1610-1619).

**Entrypoint**: no `main()` in the app tree. Real `main()` lives in the OS backend
(os_core_win32.c:1387, gated `BUILD_ENTRY_POINT_DEFINING_UNIT`), calls `BaseMainThreadEntry`
→ every `*_Init()` in dependency order → app's `EntryPoint(CmdLine*)` (app TU #includes all
`[h]`/`[c]`, single TU). App never defines main, never calls R_Init/D_Init — platform swap =
zero `#ifdef`s in app code. Our `linux_main.c` is a fused hybrid today (OS backend + app TU);
restructure steps 8-9 split it (see §6).

## 3. Lessons & gotchas

- **radii** = plural of radius; 4 corners, `corner_radii[Corner_COUNT]`, one shared value = all
  round. **dst_rect** = on-screen dest; **src_rect** dropped (no textures yet).
- **R_Handle** = 256-bit (`u64[4]`), sized so any backend's ids fit; we use slot `u64[0]` =
  casted pointer. **OS_Handle** = `u64[1]` = "just a pointer". Opaque = layout public (callers
  need sizeof), meaning private.
- **"Equip"** = attach the renderer to a window once → token. `R_WindowStart/Finish` bracket a
  window's FRAME (resolution param notices resizes; d3d11 render_d3d11.c:782-803). OUR lean API
  calls Start only on resize — reads as "resize" — but name KEPT (matches Ryan header).
- **Pixels owned by the renderer.** Never pass `void *pixels` through renderer.h (leaks the
  software impl into the contract). OS loans window identity + virtual memory only.
  `OS_PresentPixels` is a legit OS capability (GPU backend uses a swapchain instead).
- **Pixel pack/unpack impl-private** (`Vec4F32FromPacked`/`PackedFromVec4F32`, internal_fn in
  software_renderer.c): `0xAARRGGBB`, pack alpha always 0xFF, decode sets `.a=1.0`; coverage
  baked into RGB by the blend.
- **draw vs render**: D_ = authoring/recording (typed insts in arena buckets, never pixels);
  R_ = execution (rasterizes typed data, backend-agnostic). Seam: both speak the same inst
  structs. UI → D_ → R_ one-way. Backend swap = zero app changes.
- **C gotcha**: `f()` = "any args" (old-style) until C23; use `f(void)`. Target gcc default C17.
- **C precedence**: `&` binds LOOSER than `>>` — `packed & 0x00FF0000 >> 16` = `packed & 0xFF`;
  parenthesize `(packed >> 16) & 0xFF`. Also: clamp to [0,1] before `(u32)` casts (was a
  Step B review catch).
- **AlignPow2(x,b)** = `((x)+(b)-1) & ~((b)-1)`. **Mem wrappers** (`MemorySet/Zero/Copy`,
  `MemoryZeroStruct/Array`, `MemoryCopyStruct`) wrap `<string.h>` — one place to instrument;
  `// TODO: ditch libc`. **`do{}while(0)`** macro idiom.
- **Arena**: header struct lives at the front of the same allocation (we use `sizeof(Arena)`;
  Ryan reserves 128 bytes, `ARENA_HEADER_SIZE`). `Arena *current` self-ref (chain-compat:
  "which block am I in"). `ArenaAlloc` adds the header size internally — callers pass *payload*
  sizes. `OS_Reserve` returns NULL on OOM = fatal (assert).
- **internal_fn GONE** (keywords removed, 2026-08-20). **Assert(expr)** = debug-only crash
  (`BUILD_INTERNAL`). `-Wall` does NOT flag unused function params (only unused locals/statics —
  and unused STATIC functions; we have no statics anymore, see keywords-removed lesson).
- **Vec4F32** uses C11 anonymous structs (`{x,y,z,w}` and `{r,g,b,a}`) — valid under gcc default.
- **`D_Rect2D` is a macro**, not a function (C lacks default/named args): (1) injects default
  `.color = {{1,1,1,1}}` that the caller's designated init overrides (last wins); (2) named
  args at call site. Expansion ≡ `D_Rect2D_(rect, &(D_RectParams){.color={{1,1,1,1}}, …})` —
  block-scoped compound literal, copied eagerly (takes `D_RectParams *`). Returns `void` in our
  port (no caller mutates after push; Ryan returns `R_Rect2DInst *`).
- **`-export-dynamic`** = gcc/ld shorthand for `-Wl,--export-dynamic`: puts host globals in
  `.dynsym` so dlopen'd app.so binds its undefined `D_*`/`V4F32`/`R2F32P` to the host's single
  copy. Verify: `nm -D data/app | grep V4F32` → `T V4F32`.
- **gcc `-Wall` init gotchas** (Clang doesn't warn): `-Wmissing-braces` on FLAT `{1,1,1,1}` for
  a union-of-anon-structs (`Vec4F32`) → must write `{{1,1,1,1}}`. `-Woverride-init-side-effects`
  when the macro default is a FUNCTION CALL overwritten by the caller → default must be a pure
  brace initializer.
- **Hot-reload wrinkle**: the `D_CTX` global must exist ONCE. `draw_core.c` compiles ONLY into
  the platform TU; app.so compiles just app.c and binds `D_*` to the host via `-export-dynamic`
  (two `d_ctx` copies = broken: wrong bucket).
- **DeferLoop** (base_core.h): USER'S OWN spelling —
  `for(bool _defer_loop_flag = ((start),true); _defer_loop_flag; _defer_loop_flag = ((end),false))`.
  End runs on normal exit AND `continue`, not `break`/`return`. Keep the user's spelling.
- **Orphan-bucket bug** (C1 lesson): `D_BucketScope(arena)` alone makes a second bucket → app's
  rects land in the scope bucket while `D_Submit` gets the empty outer one (blank screen).
  ALWAYS pass the already-made bucket: `D_BucketScope(arena, bucket)`.
- **X11 keyword collision** (2026-08-20): `#define function static` breaks Xlib.h:178
  `int function;` (XGCValues field) → `int static;` → "expected identifier or '(' before
  'static'". GCC attributes macro-expansion parse errors to the macro DEFINITION site + its
  include chain — the base_core.h:33:18 error was a red herring (t6 with the identical first
  include passed; bisect-by-content `head -n N | gcc -x c -I src -` flipped exactly at
  `#include <X11/Xlib.h>`). FIX: system headers FIRST in the TU, project headers after.
- **Keywords removed entirely** (user decision, 2026-08-20): `function`/`internal_fn`/
  `root_function`/`global`/`local_persist`/`inline_function` no longer exist; plain extern
  functions. Single TU → duplicate names = loud compile errors; -Wall can't flag unused
  externs (the "don't wire until callers" constraint dissolved); `-export-dynamic` leaks them
  into `.dynsym` until hot reload dies (cosmetic). `root_function ≡ internal_fn ≡ static` in C
  (Ryan base_core.h:31 = `no_name_mangle function`); differs only C++ (`extern "C"`) / DLL
  builds. Only `per_thread` (= `__thread`) survives.
- **u64 `>= 0` is ALWAYS true** — unsigned wrap → infinite loop + OOB read (Str8ChopWhitespace
  on all-whitespace input; also `size - 1` underflow on size 0). Ryan's wrap-exit idiom
  `for (u64 i = size-1; i < size; i -= 1)` exits on wrap — port it verbatim; an early return
  only patches one case.
- **Chop-loop off-by-one**: a loop that exits ON the first non-ws char + `Substr8(0, i)` chops
  it ("abc" → "ab"). Ryan's `first_ws_at_end = size` + assign-then-break yields one-past-the-end.
  Both bites were in the same 9-line function.
- **total_size**: Str8ListPushNode += n->string.size AND Str8ListConcatInPlace +=
  to_push->total_size (base_strings.c:348, 391) — easy to drop when hand-rewriting QueuePush
  (we did). Also: QueuePush zset((n)->next); our PushStruct relies on arena zeroing instead.
- **Str8SkipWhitespace**: user's while-loop rewrite is CORRECT — better than Ryan's
  `first_non_ws = 1` all-space quirk (base_strings.c:899-902).
- **Rng2I64 flat view field order** (2026-08-21): `{x0, x1, y0, y1}` is WRONG — must be
  `{x0, y0, x1, y1}` to alias `{min.x, min.y, max.x, max.y}`. Rng2F32 had it right;
  Rng2I64 was a copy-paste error. Always verify flat views match the min/max struct layout.
- **Str8LitComp** (2026-08-29): `#define Str8LitComp(s) { (u8 *)(s), sizeof(s) - 1 }`
  uses compound literal syntax for static initializers. The old `Str8((u8 *)(s), sizeof(s)-1)`
  calls a function — "initializer element is not constant" error in C static arrays.
  Ryan's version uses `(U8 *)` cast; ours uses `(u8 *)` matching our type conventions.
- **`global` keyword** (2026-08-21): `#define global static` exists in base_core.h:32.
  CONTEXT §3/§5.14 were stale — user added it back. `per_thread`, `local_persist`, and
  `global` all survive; `function`/`internal_fn`/`root_function`/`inline_function` remain
  removed.
- **`OS_GetEvents` is display-scoped** (2026-08-21): takes `Arena *arena`, no window handle.
  The implementation drains the X11 Display connection (all windows). Each OS_Event carries a
  window field to identify its source. Ryan's Win32 backend uses the same pattern —
  `PeekMessage(0, 0, 0, 0, PM_REMOVE)` pumps all thread messages.
- **PlatformWindow = static global** (2026-08-21): one window, no arena/free-list needed yet.
  Allocated as `static X11Window g_x11_window` inside os_core_linux.c. Private to the OS
  implementation — callers only see `OS_Handle`. Ryan's Win32 backend uses a full
  `OS_W32_GfxState` with `window_arena` + free list + linked list — upgrade when a second
  window is needed.
- **`OS_ClientRectFromWindow` returns client-relative** (2026-08-21): `{0, 0, width, height}`,
  NOT absolute screen coords. Ryan's `GetClientRect` returns client-relative (top-left = 0,0).
  Our X11 impl must match — not `{x, y, x+w, y+h}`.
- **Resize = poll, not event** (2026-08-21): Ryan has no `OS_EventKind_Resize`. App polls
  `OS_ClientRectFromWindow` each frame and compares to last known size. ConfigureNotify updates
  the internal X11Window dims but generates no OS_Event.
- **`R_WindowStart` is per-frame, not resize-gated** (2026-08-21): Ryan calls
  `R_WindowStart` every frame unconditionally. Resize detection lives INSIDE the
  implementation (D3D11: `render_d3d11.c:782-803` compares `wnd->last_resolution`). On normal
  frames it's a no-op. Our software backend should follow the same pattern.
- **XFlush after XMapWindow** (2026-08-21): X11 batches requests client-side. `XMapWindow`
  won't show the window until the buffer flushes (via `XFlush`, `XSync`, or any server query
  like `XPending`). Without it, window appears one frame late. Add `XFlush(display)` after
  `XMapWindow` in `OS_WindowOpen`.
- **mmap backing** (2026-08-23): `OS_Reserve` → `mmap(PROT_NONE)`, `OS_Commit` →
  `mprotect(PROT_READ|PROT_WRITE)`, `OS_Release` → `munmap`. Page size from
  `sysconf(_SC_PAGESIZE)`. `ArenaPushNonZero` now commits incrementally (checks `end >
  arena->commited`, calls `OS_Commit` for the delta). Reserve is free virtual address
  space; commit is free flags; physical RAM is consumed on first write via demand paging.
  `OS_Commit`/`OS_Decommit` handle non-page-aligned pointers by rounding down the address
  and up the size. `OS_Decommit` → `mprotect(PROT_NONE)`.
- **stb_sprintf vendor** (2026-08-27): Ryan's reference modifies stb_sprintf.h (line 1: "NOTE(rjf):
  This library has been modified"). We vendor stock stb_sprintf.h into `src/third_party/` and
  use `STB_SPRINTF_DECORATE(name) ts_stbsp_##name` to prefix all symbols (`ts_stbsp_vsnprintf`,
  etc.) — avoids collisions with any libc printf. `base_string.c` defines
  `STB_SPRINTF_IMPLEMENTATION` before `#include "stb_sprintf.h"`; `base_string.h` includes the
  header (no implementation) for declaration only.
- **Font pipeline** (2026-08-23): Ryan embeds TTF bytes at build time via metagen
  (`EmbedFile` macro → byte arrays in `ui.meta.c`). Runtime uses DirectWrite (Windows) to
  open from memory. No FreeType. For Linux: stub first (hardcoded metrics, empty runs),
  FreeType port later. `F_MetricsFromFontSize`/`F_DimFromString`/`F_PushRunFromString` all
  stubbable — UI layout works without real text rendering.
- **`u128` nested braces** (2026-08-30): `UI_Key` is `u128` (a struct with `.u64[2]`).
  In designated initializers, struct members need double braces: `.key = {{0}}` not `.key = {0}`.
  GCC's `-Wmissing-braces` warns on the single-brace form. Applies anywhere a `u128`/`U128`
  is initialized in a designated initializer.
- **StackImpl macro `auto_pop`** (2026-08-30): `UI_StackSetNextImpl` sets `auto_pop = 1`
  (deferred pop — the value is consumed on the next frame). `UI_StackPushImpl` and
  `UI_StackPopImpl` set `auto_pop = 0` (immediate). `UI_AutoPopStacks` (generated) checks
  each stack's `auto_pop` flag and pops if set. This is Ryan's mechanism for one-frame
  delayed stack values (e.g., focus changes that take effect next frame).

## 4. Current file state

```
src/
base/base_core.h          # LOWERCASE types i8..i64/u8..u64/b32/f32/f64 (base_core.h:7-20), Corner,
                          #   Memory*/AlignPow2/Of/Min/Max/Clamp/KB/MB/GB/TB, DeferLoop (user's
                          #   spelling), QueuePush(_NZ)/QueuePushFront (84-94). KEYWORDS: only
                          #   per_thread/global/root_function — function/internal_fn/inline_function
                          #   REMOVED 2026-08-20. NO vec types. Guard: BASE_TYPES_H.
                          #   + u128/U128Match/U128Zero, inline_function, AbsoluteValueF32/SignF32,
                          #   i64Min/i64Max, MemberOffset/MemberOff/MemberFromOff/BaseFromMember,
                          #   EachEnumVal, DLLPushBack/DLLRemove(_NPZ)/StackPush/StackPop,
                          #   DeferLoopChecked, read_only (Phase 0, 2026-08-27).
base/base_math.h/.c       # Vec2F32/Vec4F32/Rng2F32 DEFINED HERE + V2F32/V4F32, vec ops,
                          #   Vec4F32Add/Scale (for the blend), R2F32P (USER'S spelling, not
                          #   Rng2F32P), Rng2F32Intersect (RAW max/min, no emptiness check;
                          #   DEVIATION: in base_math per Ryan's Intersection2F32 base_math.c:835
                          #   — cross-layer consumers in ui/ui_draw.c:168 + ui/ui_core.c:1598).
                          #   + Rng1U64/R1U64 (53-54, 74) — for Substr8 (2026-08-20).
                          #   + Vec2I64 (34-41) + Rng2I64 (68-85) + V2I64/Add2I64/Sub2I64
                          #   (step 6, 2026-08-21). Rng2I64 flat view fixed: {x0,y0,x1,y1}.
                          #   Phase 0 (2026-08-27): Axis2 enum + Axis2_Flip, Vec2F32.v[2],
                          #   Vec3F32, Rng1F32, Dim2F32/Pad2F32/Shift2F32/Contains2F32/Clamp1F32
                          #   declared, V2/V3/V4 compat aliases, FloorF32/CeilF32/RoundF32/
                          #   PowF32/RadFromTurnsF32/CosF32/InfinityF32/PiF32, R2F32/Intersect.
base/base_string.h/.c     # DONE (steps 1-2, 2026-08-20; user named it SINGULAR; Ryan:
                          #   base_strings). String8{str,size}, String8Node{next,string},
                          #   String8List{first,last,node_count,total_size}, MatchFlags (5 flags),
                          #   StringJoin{pre,sep,post}. 21+ plain-extern funcs: CharIsSpace/
                          #   ToLower/ToForwardSlash, CalculateCStringLength, Str8 + Str8C/Str8Lit
                          #   macros, Substr8/Str8Skip/Str8Chop/Prefix8/Suffix8, FindSubstr8,
                          #   Str8Match, Str8Split, Str8ListJoin, Str8Skip/Chop/SkipChopWhitespace,
                          #   Str8ListFirst macro + Str8ListPushNode/Push/ConcatInPlace,
                          #   U64FromStr8/CStyleIntFromStr8/F64FromStr8. Wired into linux_main.c
                          #   (step 4). Standalone fsyntax clean, zero warnings.
                          #   Phase 0 (2026-08-27): String32 type, DecodedCodepoint,
                          #   #include <stdarg.h> + vendored stb_sprintf.h (STB_SPRINTF_DECORATE
                          #   prefix ts_stbsp_*), Str32/Str32From8/Str8From32, PushStr8Copy/
                          #   PushStr8FillByte/PushStr8FV/PushStr8F, DecodeCodepointFromUtf8.
                          #   + Str8LitComp macro: compound literal `{(u8*)(s), sizeof(s)-1}`
base/base_thread_ctx.h/.c # DONE (step 3). TCTX{scratch_arenas[2], is_main_thread}
                          #   (trimmed: no logging/thread_name/file-line). per_thread
                          #   tl_tctx (base_core.h:31) + TCTXAlloc (two ArenaAlloc(MB(1),
                          #   MB(1)))/Release/SetTCTX/GetTCTX/IsMainThread, ScratchBegin
                          #   (conflicts, conflict_count) = user's index-loop port of Ryan
                          #   base_thread_ctx.c:99-123; fills Temp fields manually (≡
                          #   TempBegin); ScratchEnd = TempEnd macro (no trailing ';').
                          #   DEVIATION: Assert(scratch.arena != 0) — Ryan silently returns
                          #   a zeroed Temp when both scratch arenas conflict. First caller
                          #   = CmdLineFromStringList (step 4).
base/base_arena.h/.c      # Arena+Temp, Alloc/Release/Push/PushNonZero/PopTo/Pop/Clear,
                          #   PushArray + PushArrayNonZero (15870ce). Zero-by-default push
                          #   (§5.9). Backed by mmap (OS_Reserve→mmap PROT_NONE,
                          #   OS_Commit→mprotect RW, OS_Release→munmap). ArenaPushNonZero
                          #   commits incrementally (checks end>commited, mprotect delta).
                          #   Bounds check before commit → Assert + return 0 on OOM.
                          #   ArenaPop = Ryan's rewind-by-amount (base_arena.c:196-205),
                          #   our single-block port: offset arithmetic + amt<pos_old clamp,
                          #   no block release, no decommit. First caller = R_BatchListPush
                          #   probe rewind.
base/base_project.h/.c    # DONE (step 5). BaseMainThreadEntry(entry, argc, argv): TCTXAlloc
                          #   + is_main_thread + SetTCTX → String8List from argv[1..N] →
                          #   CmdLineFromStringList → entry(&cmdline) → TCTXRelease. Function
                          #   pointer pattern: OS backend passes EntryPoint, base_project calls
                          #   through it — keeps OS layer agnostic of app. No *_Init() calls
                          #   yet (layers don't exist). Not wired into linux_main.c yet —
                          #   step 8 (OS backend main()) calls it.
src/app/main.c             # Single TU entrypoint (step 9, 2026-08-21). Replaces linux_main.c.
                          #   X11 includes FIRST (lines 1-2) — MANDATORY (Xlib.h field
                          #   `function` collides with keyword macros; see §3). Includes ALL
                          #   base/draw/os/renderer/ui .c files + generated os_gfx.meta.c +
                          #   generated ui.meta.c.
                          #   Frame loop is Ryan's shape:
                          #   OS_GetEvents → poll OS_ClientRectFromWindow → R_WindowStart
                          #   (every frame, resize detection is inside the impl) →
                          #   R_BeginFrame → D_BeginFrame → D_BucketMake → D_BucketScope { app }
                          #   → D_Submit → R_WindowFinish → D_EndFrame → R_EndFrame →
                          #   ArenaClear. No hot reload, no dlopen, no app.so.
os/os_core.h              # OS_Handle(u64[1]), OS_PageSize, Reserve/Commit/Decommit/Release,
                          #   PresentPixels. mmap-backed (2026-08-23).
os/os_gfx.h               # DONE (step 7, 2026-08-21). Window/event types: OS_Modifiers (u32
                          #   bitmask), OS_Key (GENERATED from os_gfx.mdesk), OS_EventKind
                          #   (8 values), OS_WindowFlags, OS_Event{next,prev,window,kind,
                          #   modifiers,key,character,position,scroll,path}, OS_EventList,
                          #   OS_CursorKind (12 values). Includes os_core.h + base_arena.h
                          #   + base_math.h + base_string.h + generated/os_gfx.meta.h.
                          #   OS_Key enum + os_g_key_string_table generated via metadesk.
os/os_gfx.c               # os_gfx.h + generated/os_gfx.meta.c + OS_StringFromKey()
                          #   (one-liner: os_g_key_string_table[key]).
os/os_gfx.mdesk           # @table(name, string) OS_KeyTable (92 rows), @enum OS_Key,
                          #   @data(String8) @core os_g_key_string_table. Generates
                          #   os_gfx.meta.h (enum) + os_gfx.meta.c (string table).
os/os_core_linux.c         # DONE (step 8, 2026-08-21; mmap 2026-08-23). X11 implementations:
                          #   static global X11Window g_x11_window (one window, no arena/free-list).
                          #   Functions: OS_HandleFromPointer, OS_PageSize(sysconf),
                          #   OS_Reserve(mmap PROT_NONE)/Commit(mprotect RW)/Decommit(mprotect
                          #   NONE)/Release(munmap), OS_PresentPixels(XPutImage), OS_InitGfx(no-op),
                          #   OS_WindowOpen(X11), OS_WindowClose, OS_GetEvents(XNextEvent→OS_EventList),
                          #   OS_MouseFromWindow(XQueryPointer),
                          #   OS_ClientRectFromWindow({0,0,w,h}). Key mapping FIXME'd.
renderer/renderer.h       # D.2 CONTRACT LANDED (c590352), still lean: base_core.h+base_math.h+
                          #   os_core.h+base_arena.h (DECISION: arena now included — batch/pass
                          #   helpers take the CALLER's arena; amends the old no-arena lock, §5.11).
                          #   R_Rect2DInst { dst_rect, colors[4], corner_radii[4], softness,
                          #   border_thickness }. New D.2 types: R_Batch{next,value,byte_count,
                          #   byte_capacity,instance_count,instance_capacity}, R_BatchList
                          #   {first,last,batch_count,instance_count,byte_count},
                          #   R_BatchGroup2DParams{clip,transparency}/Node{next,batches,params}/
                          #   List{first,last,count}, R_PassKind{NULL,UI,COUNT},
                          #   R_PassParams_UI{rects}, R_Pass{kind, union{params,params_ui}},
                          #   R_PassNode{next,v}, R_PassList{first,last,count}. Declared:
                          #   R_PassListPush(Arena*,R_PassList*,R_PassKind)→R_Pass*,
                          #   R_BatchListPush(Arena*,R_BatchList*,u64 cap,u64 inst_size)→void*
                          #   = ptr to NEW INSTANCE (NOT the batch — review catch),
                          #   R_BatchListPushStruct macro (no (type*) cast — fine in C).
                          #   Signature CHANGED: R_WindowSubmit(R_Handle, R_PassList*) was
                          #   (rects, rect_count).
renderer/software_renderer.h  # mostly empty (just includes renderer.h)
renderer/software_renderer.c  # rasterizer COMPLETE: SDF rounded rects + softness + border rings +
                          #   src-over blend + 0xAARRGGBB pack. Impl-private pack/unpack here.
                          #   15870ce: R_SoftwareWindow now {window,arena,pixels,width,height,
                          #   R_PassList *passes}; R_WindowSubmit stores passes (new sig).
                          #   R_PassListPush = node-first, returns &node->v (LANDED).
                          #   R_BatchListPush = full probe/grow/new-batch/LINK/counters port of
                          #   render_core.c:85-124 (LANDED, adc6a6c). R_WindowFinish (d7e7a4a):
                          #   passes→groups→batches→instances walk; per-rect [2] = clip
                          #   intersect via Max/Min (c_x0..c_y1) THEN floor/ceil THEN Clamp
                          #   into [0,width]x[0,height]; empty-interval skip; [6] src_a =
                          #   cover*color.a*group->params.transparency. NOTE: x1/y1 use
                          #   CEIL (floorf there = lost partial edge column, a past review
                          #   catch); group params snapshotted per-group INSIDE the walk
                          #   loop (was a stale-first-group bug).
app.h / app.c             # DEAD — `app_update_and_render` moved into src/app/main.c (step 9).
                          #   3 rects: bg dark; orange panel r30 s2; white outlined box.
                          #   C2 PROOF: panel wrapped in D_PushTransparency(0.5f)/Pop; box in
                          #   D_PushClipRect(panel_rect)/Pop.
draw/draw_core.h          # (USER RENAMED from plan's draw.h, mirrors ui_core.h/renderer_core.h)
                          #   D_Bucket{passes, current_stack_gen, last_cmd_stack_gen} (d7e7a4a;
                          #   rects/rect_count/rect_capacity GONE), D_RectParams (4-name
                          #   unions: corner_radius/radius/corner/r, border_thickness/border/
                          #   thickness/t, softness/soft/s), D_CTX{active_bucket/arena,
                          #   clip_rects[16]+top, transparency_stack[16]+top}, extern d_ctx
                          #   (TODO not global), D_BucketMake/PushBucket(Arena*,D_Bucket*)/
                          #   PopBucket/D_BucketScope(arena,bucket), D_Rect2D_+macro
                          #   (default {{1,1,1,1}}), D_BeginFrame/EndFrame/Submit, clip trio +
                          #   transparency trio (external linkage for app.so binding).
draw/draw_core.c          # d_ctx global; BucketMake = PushStruct only (arena zeroes → gens 0);
                          #   D_PassFromBucket reuses passes.last if R_PassKind_UI else push;
                          #   D_Rect2D_ = NO-BAKE GROUPING (d7e7a4a): guard `if (bucket)`;
                          #   group-open on `last==NULL || current != last` → PushStruct node,
                          #   snapshot D_TopClipRect()/D_TopTransparency(), QueuePush link +
                          #   count++, THEN `last = current` (the Ryan-missing sync); inst =
                          #   R_BatchListPushStruct(...,256,R_Rect2DInst) filled raw — NO
                          #   intersect, NO alpha multiply (both live in R_WindowFinish now).
                          #   Push/Pop* bump active_bucket->current_stack_gen (guarded).
                          #   D_Submit = R_WindowSubmit(equip, &bucket->passes) (2-arg).
                          #   Compiled INTO PLATFORM TU ONLY (hot-reload wrinkle).
ui/ui.mdesk              # Copied from root_basic/code/ui/ui.mdesk with minimal changes.
                          #   UI_IconTable (49 rows) + UI_StackTable (28 rows).
                          #   11 generators: @enum UI_IconKind, @data ui_g_icon_kind_string_table,
                          #   @gen(structs) node types, @gen UI_DeclStackNils/UI_InitStackNils,
                          #   @gen UI_DeclStacks/UI_InitStacks, @gen UI_AutoPopStacks,
                          #   @gen function decls, @gen @c defer helpers (#if 0),
                          #   @gen(functions) @c 112 stack function bodies.
                          #   Line 156 review catch: `&state->` not `$state->` (address-of nil top).
ui/ui_core.h             # Hand-written types → #include "generated/ui.meta.h" → UI_State.
                          #   Types: UI_Key(u128), UI_FocusKind, UI_SizeKind/UI_Size,
                          #   UI_TextAlignment, UI_BoxFlag/UI_BoxFlags, UI_SignalFlag/UI_SignalFlags,
                          #   UI_Signal. Minimal UI_Box (14 fields: tree links, key, flags,
                          #   pref_size[2], child_layout_axis, hover_cursor, opacity).
                          #   NO extension pointers yet (deferred until needed).
                          #   UI_BoxSlot, UI_State (embeds UI_DeclStackNils + UI_DeclStacks).
                          #   #include "generated/ui.meta.h" BEFORE UI_State.
                          #   Defer macros for all 28 stacks. UI_Pixels helper macro.
                          #   Includes: base_core, base_math, base_arena, draw_core, os_gfx, font_core.
ui/ui_draw.h             # Single declaration: UI_Draw(void). Includes ui_core.h.
ui/ui_draw.c             # UI_Draw — depth-first post-order walk, pushes D_Rect2D per box.
                          #   Sections: push opacity, drop shadow, background + hot/active
                          #   effects, border + hot border, clip push, pop clips/disabled/
                          #   opacity. No text/cursor/focus/bucket/custom yet.
                          #   Deviation: Rng2F32Intersect (our name) vs Ryan's Intersection2F32.
ui/ui_core.c             # global ui_g_nil_box (self-referencing), per_thread ui_state.
                          #   UI_KeyZero/KeyMatch, UI_BuildArena/PushArena,
                          #   UI_BeginFrame/EndFrame/BeginBuild/EndBuild.
                          #   UI_BoxMake (allocate + read stacks + tree push), UI_BoxIsNil,
                          #   UI_Root, UI_BoxRecurseDepthFirst, UI_BoxEquipStyle, UI_LayoutRoot.
                          #   UI_PushCornerRadius/PopCornerRadius (4-corner convenience).
                          #   UI_PushPrefSize/PopPrefSize (axis-switch convenience).
                          #   StackImpl macros: StackTopImpl, StackPushImpl, StackPopImpl,
                          #   StackSetNextImpl (ports of Ryan ui_core.c:1986-2017).
                          #   #include "generated/ui.meta.c" at end.
                          #   Review catch: .key = {{0}} needed double braces (u128 = struct).
ui/generated/ui.meta.h   # GENERATED from ui.mdesk. Node types (28), UI_DeclStackNils,
                          #   UI_InitStackNils, UI_DeclStacks, UI_InitStacks, UI_AutoPopStacks,
                          #   112 function prototypes, UI_IconKind enum, ui_g_icon_kind_string_table.
ui/generated/ui.meta.c   # GENERATED from ui.mdesk. 112 stack function bodies (Top/Push/Pop/
                          #   SetNext × 28 stacks), icon string table data.
tools/metadesk.py         # Python metadesk code generator (~700 lines). Parses .mdesk files,
                          #   generates .meta.h/.meta.c. Features: @table, @enum, @flags,
                          #   @struct, @data, @gen, @expand, @embed_string. Expression language:
                          #   $(a.field), $(=>N) padding, $(a ?? b) ternary, $(a .. b) concat.
                          #   Run: `python3 tools/metadesk.py` (defaults to src/ folder).
                          #   Generates: os_gfx.mdesk → OS_Key enum + os_g_key_string_table.
                          #   Generates: ui.mdesk → UI_IconKind enum + 112 stack functions.
```

### Locked interfaces

```c
// os/os_core.h
u64      OS_PageSize(void);                     // sysconf(_SC_PAGESIZE)
OS_Handle OS_HandleFromPointer(void *p);
void *OS_Reserve(u64 bytes);                    // mmap(PROT_NONE), page-aligned
void   OS_Commit(void *ptr, u64 bytes);         // mprotect(PROT_READ|PROT_WRITE), page-aligned
void   OS_Decommit(void *ptr, u64 bytes);       // mprotect(PROT_NONE), page-aligned
void   OS_Release(void *ptr, u64 bytes);        // munmap, page-aligned
void   OS_PresentPixels(OS_Handle window, void *pixels, i32 width, i32 height);

// os/os_gfx.h
void      OS_InitGfx(void);
OS_Handle OS_WindowOpen(OS_WindowFlags flags, Vec2I64 size, String8 title);
void      OS_WindowClose(OS_Handle handle);
Rng2F32   OS_ClientRectFromWindow(OS_Handle handle);  // client-relative {0,0,w,h}
OS_EventList OS_GetEvents(Arena *arena);               // display-scoped, no window handle
Vec2F32   OS_MouseFromWindow(OS_Handle handle);
String8   OS_StringFromKey(OS_Key key);                // generated table lookup

// renderer.h — no pixels, no backbuffer
R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height);
void     R_WindowUnequip(OS_Handle window, R_Handle equip);
void     R_BeginFrame(void); void R_EndFrame(void);
void     R_WindowStart(R_Handle equip, i32 width, i32 height);   // per-frame
void     R_WindowSubmit(R_Handle equip, R_PassList *passes);     // D.2 (was rects, count)
void     R_WindowFinish(R_Handle equip);

// renderer.h — D.2 batch/pass building (caller's arena; renderer.h now includes base_arena.h)
R_Pass *R_PassListPush(Arena *arena, R_PassList *list, R_PassKind pass_kind);
void   *R_BatchListPush(Arena *arena, R_BatchList *list, u64 capacity, u64 instance_size);
#define R_BatchListPushStruct(arena, list, capacity, type)                     \
	R_BatchListPush((arena), (list), (capacity), sizeof(type))
```

## 5. Locked decisions

1. **ui → draw → render layering**, typed instance structs (no render-command enum).
2. **Software renderer first**, GPU backend later behind the same `renderer.h`.
3. **Equip-style API** — renderer owns its framebuffer; contract backend-agnostic.
4. **Pixels owned by the renderer**; OS loans window identity + memory; present backend-internal.
5. **One state struct, no loose statics** — future: per-window equip structs + handles,
   shared device global + mutex, per-thread `_Thread_local` ctxs (Ryan's `per_thread D_TCTX`,
   draw.c:9-194).
6. **Arena: minimal single-block, mmap-backed** (2026-08-23). Reserve is free virtual
   address space; commit is incremental via mprotect. No chaining yet (§7 TODO). No
   decommit on pop — pages stay committed, OS reclaims under pressure.
7. **App signature `void app_update_and_render(D_Bucket*, i32, i32)`** — supersedes the old
   `(rects, max_rects, w, h)`; count lives in the bucket. DONE in C1.
8. **NO auto-clear in the renderer** — full-screen bg rect is explicit (every pixel accountable
   to a pushed rect; a broken UI element can't be mistaken for a clear backdrop).
9. **DEVIATION: `ArenaPush` ZEROES by default** (`ArenaPushNonZero` = raw bump; `ArenaClear` =
   pos-reset, not memset). Revisit when porting draw.c (Ryan's push = raw; hot loops expect it —
   flip or translate carefully).
10. **Build flags split**: `BUILD_INTERNAL` (debug asserts, dlfcn/err.h includes) vs
    `BUILD_HOT_RELOAD` (dlopen path in linux_main.c); both in compile_flags.txt.
11. **renderer.h includes base_arena.h** (D.2; amends §4's old "NO arena include" lock). The
    batch/pass helpers take the CALLER's arena (frame_arena), so `Arena *` crosses the
    draw→render seam. Keeps renderer.h self-contained — vs Ryan's zero-include render_core.h,
    which relies on include order (base/base_inc.h before render/render_inc.h,
    samples_ui_main.c:13-18).
12. **D.2 scope**: full passes layer now (`R_PassKind_UI` only; G0 3D pass later);
    `R_BatchListPush` grows batches aligned like Ryan (PushArrayNoZero of U8, align 1 — sizes
    are 4-aligned, arena base aligned); `R_BatchListPush` returns `void *` = pointer to the NEW
    INSTANCE, not the batch; `R_BatchListPushStruct` macro omits Ryan's `(type *)` cast (valid C).
13. **ArenaPop(Arena*, u64 amount)** = Ryan's rewind-by-amount (base_arena.c:196-205); our
    single-block port: `pos_new = offset - amount` guarded by `amount < pos_old`, then
    `ArenaPopTo` (floors at sizeof(Arena)). First (and so far only) caller = R_BatchListPush's
    probe rewind — it's what makes the (b) grow-in-place path read as one line instead of
    ArenaOffset/ArenaPopTo bookkeeping. R_PassListPush must return the LINKED pass (`&node->v`),
    never a standalone copy (draw.c:295-305 D_PassFromBucket relies on identity).
14. **Static-function keywords** (2026-08-20, user decision): `function`/`internal_fn`/
    `inline_function` don't exist — plain extern linkage everywhere. `root_function`
    (= `static`), `global` (= `static`), `per_thread` (= `__thread`), and `local_persist`
    (= `static`) all survive. Single TU → duplicate names are loud compile errors; -Wall
    can't flag unused externs.
15. **System headers FIRST** in any TU (X11 before project headers) — Xlib.h uses `function`
    as a struct field; any keyword macro expanding there = parse error (GCC blames the macro
    definition site — see §3).
16. **Port-then-wire**: ported base layers are written + standalone-checked but only
    `#include`d into linux_main.c when their first caller lands (base_string.c AND
    base_thread_ctx.c wait for CmdLine, step 4). Extern linkage means no unused warnings
    either way. Wired as of step 4 (base_command_line.c is their first caller).
17. **`global` keyword** (2026-08-21): `#define global static` exists in base_core.h:32.
    Used for file-scope state (e.g. `global X11Window g_x11_window` in os_core_linux.c).
    `root_function` (= `static`) also exists. The keywords `function`/`internal_fn`/
    `inline_function` remain removed. `per_thread`, `local_persist`, `global`, and
    `root_function` all survive.
18. **OS split: core vs gfx** (2026-08-21): `os_core.h` = memory/handles/present (backend-
    agnostic); `os_gfx.h` = windows/events/input (platform-specific). Matches Ryan's
    `os/core/` vs `os/gfx/` split. os_gfx.h includes os_core.h + base_arena.h + base_math.h
    + base_string.h.
19. **Resize = poll, not event** (2026-08-21): no `OS_EventKind_Resize`. App polls
    `OS_ClientRectFromWindow` each frame and compares to last known size. Ryan's pattern.
20. **`R_WindowStart` is per-frame, not resize-gated** (2026-08-21): Ryan calls
    `R_WindowStart` every frame unconditionally. Resize detection lives INSIDE the
    implementation (D3D11: `render_d3d11.c:782-803`). On normal frames it's a no-op.
21. **One window = static global** (2026-08-21): `X11Window g_x11_window` is file-scope
    static inside os_core_linux.c. No arena/free-list needed for one window. Upgrade to
    `LinuxGfxState` with `window_arena` when a second window is needed (Ryan's
    `OS_W32_GfxState` pattern).
22. **OS split: core vs gfx** (2026-08-21): `os_core.h` = memory/handles/present (backend-
    agnostic); `os_gfx.h` = windows/events/input (platform-specific). Matches Ryan's
    `os/core/` vs `os/gfx/` split. os_gfx.h includes os_core.h + base_arena.h + base_math.h
    + base_string.h.
23. **Resize = poll, not event** (2026-08-21): no `OS_EventKind_Resize`. App polls
    `OS_ClientRectFromWindow` each frame and compares to last known size. Ryan's pattern.
24. **`R_WindowStart` is per-frame, not resize-gated** (2026-08-21): Ryan calls
    `R_WindowStart` every frame unconditionally. Resize detection lives INSIDE the
    implementation (D3D11: `render_d3d11.c:782-803`). On normal frames it's a no-op.
25. **One window = static global** (2026-08-21): `X11Window g_x11_window` is file-scope
    static inside os_core_linux.c. No arena/free-list needed for one window. Upgrade to
    `LinuxGfxState` with `window_arena` when a second window is needed (Ryan's
    `OS_W32_GfxState` pattern).
26. **Metadesk** (2026-08-29): Python code generator (`tools/metadesk.py`) parses `.mdesk`
    files → `.meta.h`/`.meta.c`. Run: `python3 tools/metadesk.py` (defaults to `src/`).
    Generates: `os_gfx.mdesk` → `OS_Key` enum + `os_g_key_string_table`.
    Next: `draw.mdesk` for stack types (linked-list stacks TBD).
27. **Minimal UI_Box** (2026-08-30): 14 fields only — tree links, key, flags, pref_size[2],
    child_layout_axis, hover_cursor, opacity. Extension pointers (`ext_text`, `ext_rect_style`,
    `ext_bucket`, `ext_custom_draw`) deferred until text/draw layers need them. Struct grows
    additively — no ABI concerns in single TU.
28. **`root_function` added back** (2026-08-30): `#define root_function static` exists in
    base_core.h. Used throughout ui_core.c and generated function bodies. Different from
    `function` (removed) — `root_function` = explicit internal linkage, `function` = was
    implicit no-mangle in Ryan's C++ build.

## 6. Status

- **C1/C2 DONE** (C1: 5c65d48 "draw layer"; C2: a29635e/6826289): draw layer + clip/
  transparency stacks via **the bake** — D_Rect2D_ intersected geometry and multiplied
  alpha. Bake produced "styled" clips (truncated geometry keeps radius/softness/border →
  rounded border at the cut line). **DEAD since D.2** — proper scissor = hard 90° cut.
  DoD anchor for clip tests: box (250,250)→(500,450) clipped by panel (100,100)→(400,400);
  proof is size-dependent (resize >~600×550 → box fits inside panel → clip invisible).
- **D.2 COMPLETE** (c590352 contract; adc6a6c helpers; dbb7262/d7e7a4a/ce6d9d4 finish):
  current state = §4 file map. Durable catches: (1) **REFERENCE BUG** — Ryan's
  `last_cmd_stack_gen` is READ (draw.c:325) but never assigned anywhere; our `last =
  current` sync on group creation is the missing line (without it, every rect becomes its
  own group after the first stack change). (2) x1/y1 pixel bounds MUST be ceilf — floorf
  loses the partial edge column (visible with softness/AA). (3) Group params snapshotted
  INSIDE the group walk loop — outside = stale-first-group bug. (4) Window clamp required —
  identity clip ±1e30 alone lets off-window rects write OOB. (5) `--build-platform`
  COMPILES again (first time since C2); `-fsyntax-only -Wall -DBUILD_INTERNAL
  -DBUILD_HOT_RELOAD` clean, zero warnings. DoD met: hard 90° clip cut, panel 0.5 alpha,
  bg fullscreen, resize correct.
- **BASE STRING LAYER DONE** (2026-08-20; restructure steps 1-2): keyword experiment →
  concept removed entirely (see §3/§5.14); base_string.h/.c ported — 21 funcs, review
  catches: ChopWhitespace unsigned-wrap + off-by-one ("abc"→"ab"), total_size dropped in
  both list funcs, Str8SkipWhitespace improved rewrite. Verified: standalone fsyntax clean,
  full TU clean, zero warnings.
- **THREAD CTX DONE** (2026-08-20; step 3): base_thread_ctx.h/.c ported + reviewed — user's
  index-based conflict loop ≡ Ryan's pointer walk (base_thread_ctx.c:99-123); manual Temp
  fill ≡ TempBegin; review nits fixed (misleading NOTE comment dropped, ScratchEnd macro
  trailing ';' removed). DEVIATION: Assert(scratch.arena != 0) on both-conflict. Verified:
  standalone `gcc -fsyntax-only -Wall -I src -x c -` clean.
- **BASE COMMAND LINE DONE** (2026-08-20; step 4): base_command_line.h/.c ported — CmdLine
  hash-table parser + OptB32/String/F64/I64 accessors. CmdLineFromStringList is ScratchBegin's
  FIRST caller — step 4 also wired base_string.c + base_thread_ctx.c + base_command_line.c
  into linux_main.c (lines 11-14). Verified: standalone fsyntax clean.
- **BASE PROJECT DONE** (2026-08-21; step 5): base_project.h/.c — BaseMainThreadEntry
  (function-pointer bridge between OS backend and app). TCTX setup + CmdLine parse + entry
  call + teardown. No *_Init() calls yet (layers don't exist). Not wired into linux_main.c
  yet — step 8 (OS backend main()) calls it.
- **VECI2I64 DONE** (2026-08-21; step 6): Vec2I64 + Rng2I64 + V2I64/Add2I64/Sub2I64 in
  base_math.h. Rng2I64 flat view bug caught during review: {x0,x1,y0,y1} → fixed to
  {x0,y0,x1,y1}. Matches Rng2F32 pattern.
- **OS_GFX.H DONE** (2026-08-21; step 7): os_gfx.h — OS_Modifiers, OS_Key (~80 values),
  OS_EventKind, OS_WindowFlags, OS_Event, OS_EventList. Declarations: OS_InitGfx,
  OS_WindowOpen, OS_WindowClose, OS_ClientRectFromWindow, OS_GetEvents, OS_MouseFromWindow.
  Includes os_core.h + base_arena.h + base_math.h + base_string.h.
- **OS_CORE_LINUX.C DONE** (2026-08-21; step 8): X11 implementations — static global
  X11Window g_x11_window, OS_HandleFromPointer, OS_Reserve/Commit/Release,
  OS_PresentPixels, OS_InitGfx(no-op), OS_WindowOpen, OS_WindowClose, OS_GetEvents
  (XNextEvent→OS_EventList), OS_MouseFromWindow, OS_ClientRectFromWindow({0,0,w,h}).
  Key mapping FIXME'd.
- **RESTRUCTURE COMPLETE** (2026-08-21): all 10 steps DONE. Single TU build
  (`gcc src/app/main.c -I src -g -Wall -lX11 -lm → data/app`), hot reload killed,
  app.c/app.h dead, linux_main.c → src/app/main.c. `-fsyntax-only -Wall -DBUILD_INTERNAL`
  clean, zero warnings. Review: R_WindowStart per-frame (matches Ryan), XFlush added after
  XMapWindow, teardown order correct (R_WindowUnequip → OS_WindowClose).
- **MMAP DONE** (2026-08-23): `OS_Reserve` → `mmap(PROT_NONE)`, `OS_Commit` →
  `mprotect(PROT_READ|PROT_WRITE)`, `OS_Decommit` → `mprotect(PROT_NONE)`,
  `OS_Release` → `munmap`. `OS_PageSize` → `sysconf(_SC_PAGESIZE)`. Arena incremental
  commit: `ArenaPushNonZero` checks bounds, commits page-aligned delta on demand. Review
  catch: guard `if (end > arena->commited)` before commit to avoid syscall on every push.
  `OS_Commit`/`OS_Decommit` handle non-page-aligned ptrs via offset rounding.
- **PHASE 0 DONE** (2026-08-27): base prerequisites for ui/ port. base_core.h: u128,
  U128Match/Zero, inline_function, i64Min/i64Max, SignF32, AbsoluteValueF32,
  MemberOffset/MemberOff/MemberFromOff/BaseFromMember, EachEnumVal, DLL/Stack macros,
  DeferLoopChecked, read_only. base_math.h/.c: Axis2+Flip, Vec2F32.v[2], Vec3F32,
  Rng1F32, Dim2F32/Pad2F32/Shift2F32/Contains2F32/Clamp1F32, V2/V3/V4 aliases,
  FloorF32/CeilF32/RoundF32/PowF32/RadFromTurnsF32/CosF32/InfinityF32/PiF32, R2F32,
  Add2F32, Sub2F32, V3F32. base_string.h/.c: String32, DecodedCodepoint, vendored
  stb_sprintf (ts_stbsp_* prefix), Str32/Str32From8/Str8From32, PushStr8Copy/
  PushStr8FillByte/PushStr8FV/PushStr8F, DecodeCodepointFromUtf8. Verified: full TU
  `-fsyntax-only -Wall -DBUILD_INTERNAL` clean, zero warnings.
- **METADESK DONE** (2026-08-29): Python code generator (`tools/metadesk.py`) parses `.mdesk`
  files and generates `.meta.h`/`.meta.c`. Verified against all 4 reference mdesk files
  (os_gfx, draw, ui, render_d3d11). Features: @table, @enum, @flags, @struct, @data,
  @gen, @expand, @embed_string, expression language (`??`, `..`, `=>N` padding).
  os_gfx.mdesk generated and wired: OS_Key enum + os_g_key_string_table now generated
  from table; OS_StringFromKey() reads from generated table. Str8LitComp fixed: compound
  literal syntax `{(u8*)(s), sizeof(s)-1}` for static initializers.

- **PHASE 4+5 DONE** (2026-08-30): Stack system + minimal UI_Box. `ui.mdesk` adapted from
  Ryan's reference (28 stacks, 112 generated functions). `ui_core.h`: hand-written types
  (UI_Key, UI_Box 14 fields, UI_Size, UI_FocusKind, UI_BoxFlags, UI_Signal) → generated
  include → UI_State with embedded stacks → defer macros. `ui_core.c`: self-referencing nil
  box, StackImpl macros (Top/Push/Pop/SetNext), composition helpers (CornerRadius, PrefSize).
  Review catches: (1) mdesk line 156 `$state→` → `&state→` (address-of, not expression);
  (2) switch fallthrough in PushPrefSize/PopPrefSize (dead PrefHeight in Axis2_X case);
  (3) `.key = {{0}}` double braces for u128 struct initializer. Extension pointers deferred
  until text/draw layers need them. `ui_g_mono_font_hash` referenced directly (no EmbedFile
  yet — see §7 TODO). Build: clean except pre-existing `sym` warning.
- **UI STATE MGMT DONE** (2026-09-09): UI state allocation + per-thread selection + cleanup.
  `UI_StateAlloc`/`UI_SelectState`/`UI_StateRelease`/`UI_SelectedState` implemented.
  `UI_State` struct with `build_gen`, `frame_arenas[2]`, `build_arenas[2]`, `arena`.
  Lazy init in `UI_BeginFrame` (first call allocates 4 arenas @ 64GB reserve / 1MB commit each).
  Build arena cycling via `build_gen % 2`. `UI_PushArena` returns `frame_arenas` (fix: was `build_arenas`).
  `UI_KeyFromString` (djb2 hash) implemented for string→key conversion.
  Nil box self-pointers uncommented (global `ui_g_nil_box` self-referencing).
  `UI_StateRelease(UI_SelectedState())` called in main.c teardown.
- **PHASE 6 COMPLETE** (2026-09-09): ui_draw + main wiring + UI state mgmt + layout fixes.
  `ui_draw.c`: post-order walk with push_count/pop_count clip/transparency stacking.
  Draws: drop shadow, background (padded), hot/active effects (simplified), border (padded),
  clip with parent intersection. Leaf-only cleanup.
  `main.c`: test UI tree (panel + button) with flags: DrawBackground, DrawBorder,
  DrawHotEffects, DrawActiveEffects, Clip, Clickable, Hoverable.
  Frame loop: OS_GetEvents → UI_BeginFrame → UI_BeginBuild → UI_EndBuild → UI_Draw → UI_EndFrame
  inside D_BucketScope.
  **Bug fixes (2026-09-11)**: UI_BoxMake nil-sentinel init (first/last/next/prev), UI_BoxIsNil
  NULL check, UI_LayoutRoot child iteration (root->first), UI_BoxRecurseDepthFirst nil handling.

### Next: Phase 7 — Event Handling

Phase 4+5 done (stack system compiles + links). Phase 6: ultra-minimal layout + draw.

- **6a DONE**: UI_BoxFlags expanded (7 new flags: Clip/DrawBackground/DrawBorder/
  DrawDropShadow/DrawHotEffects/DrawActiveEffects/Disabled). UI_Box expanded (14→24 fields:
  calc_size, calc_rel_pos, rect, hot_t, active_t, disabled_t, background_color,
  border_color, corner_radii[4], border_thickness). UI_BoxRec struct added.
  Declarations: UI_Root, UI_BoxRecurseDepthFirst(+Post macro), UI_BoxEquipStyle,
  UI_LayoutRoot.
- **6b DONE**: UI_Root (accessor), UI_BoxRecurseDepthFirst (Ryan port with MemberFromOff),
  UI_BoxMake (allocate + read stacks + tree push), UI_BoxEquipStyle, UI_BeginBuild
  (create root + push default style stacks), UI_EndBuild (pop parent + run layout).
- **6c DONE**: UI_LayoutRoot — recursive, 3-pass: (1) Pixels→calc_size, (2) post-order
  ChildrenSum/LargestChild, (3) sequential pack + rect write. Deviation from Ryan:
  recursive (not iterative) traversal; only handles Pixels, ChildrenSum, LargestChild
  (no Pct, no overflow, no strictness).
- **6d DONE**: ui_draw.h + ui_draw.c — depth-first post-order walk with push/pop via
  traversal's push_count/pop_count. Draws: drop shadow, background (padded), hot/active
  effects (simplified single-rect overlays), border (padded), clip stack with parent
  intersection. Cleanup at leaf nodes only.
- **6e DONE**: Wired into main.c frame loop with test UI tree (panel + button).
  UI_BeginFrame/BeginBuild/EndBuild/Draw/EndFrame integrated into D_BucketScope.
- **6f DONE**: Layout bug fixes — nil-sentinel init, NULL checks, correct tree iteration.

Then: GPU backend behind the same `renderer.h`; real `os/` layer (window/events/input/
memory/present) — arena upgrades (chaining, `OS_Release`/`ArenaRelease`, `_Thread_local`
scratch arenas).

## 7. TODOs

- `(chain)` single-block → chaining; `(paging)` commit-tracking branch — re-add on upgrade
- `(reserve)` R_WindowEquip lacks `Assert(pixels != NULL)` (match R_WindowStart)
- `(reserve-first)` R_WindowStart releases OLD pixels before reserving NEW; reserve-first
  is the safer habit
- ~~`(mmap)` OS_Reserve/Commit/Release → real mmap/munmap~~ DONE (2026-08-23)
- `(layout)` Implement UI_SizeKind_PercentageOfParent + UI_SizeKind_Fill (Phase 7.1)
- `(gradient)` per-corner color lerp (uses colors[0] today)
- `(transform)` D_PushTransform/Top deferred — rect→quad needs rasterizer work
- `(study)` software_renderer.c:135-137 "estudar melhor essa etapa de rasterization"
- `ditch libc` (err.h/stdio.h/stdlib.h/string.h deps in base/linux)
- `(embed_file)` understand Ryan's `EmbedFile` metagen for font TTF embedding (ui.meta.c byte arrays)
- cosmetic: `commited` → `committed` in struct Arena
- notes.txt: X11 entrypoint / opaque-handles question, root-window-vs-one-window, ref video

## 8. Q&A (unique items only)

- **Inst suffix** = "instance" — the concrete drawable copy (its own rect/color/radius) pushed
  into a bucket, vs the type/function `R_Rect2D`.
- **Who calls `R_WindowSubmit`?** Nobody directly — `D_Submit` wraps it (draw owns the bucket).
  `R_WindowStart`/`R_WindowFinish` ARE called directly by the loop.
- **Do statics break multithreading?** Yes. Ryan: per-window heap structs + handle; one shared
  device global guarded by mutex; per-thread state in `_Thread_local`.
- **Why 1e30 identity, not 1e31?** No magic exponent. Identity only needs
  `Max/Min(x, identity) == x` for every real screen coord → anything comfortably above screen
  dims and below `FLT_MAX` (~3.4e38) works identically. 1e30 leaves ~8 orders of headroom so it
  can't overflow in arithmetic. `FLT_MIN` is wrong (tiny positive ~1.17e-38).
- **Is the rounded border at the clip line intentional?** Was a bake artifact (DEAD since
  D.2): truncated geometry kept its styling, so the rasterizer styled the cut edges. Ryan's
  scissor is always a hard 90° cut — what we have now.
- **Is 2D text a rect or something else?** A rect — each glyph is a textured quad:
  `D_Rect2D(dst, .texture=..., .src=..., .color=...)` (draw.c:392-399, D_StyledRuns2D breaks
  runs into glyph pieces). No separate text inst in the UI pass. When text lands,
  R_Rect2DInst regains src_rect + a texture handle and R_BatchGroup2DParams gains albedo_tex
  (batch on the same atlas) — additive, rides the D.2 machinery.
- **What is a second pass for?** The G0 (3D) pass: e.g. U_EntityPreview embeds a 3D viewport in
  a UI box — grabs the G0 pass, sets viewport/near-far/view/projection, pushes D_Sprite3D
  (g0_thread_user.c:575-612). One bucket carries UI + G0 passes in first-use order; the backend
  draws the pass list in order (render_d3d11.c:922 UI → 1038 G0).
- **Why does the build pass without the `.c` includes?** The linker only resolves *referenced*
  symbols; includes become mandatory when the frame loop calls the renderer API.
- **Does `void *pixels` lock us to software?** Yes — banned from renderer.h; renderer owns its
  framebuffer, present is backend-internal.
- **Why Pad2F32(box->rect, 1) on background?** Shrinks the rect by 1px on each side so the
  background doesn't overlap the border. The border is drawn on the padded edge; the background
  sits inside. Without the pad, the border's inner half would be covered by the background fill.
- **What does the drop shadow do?** Shifts the rect down-right by `shift` pixels, then pads it
  outward by `shift*2` — so it grows by `shift` on all sides, centered on the shifted position.
  The result: a blurred black rect behind the box, offset to the bottom-right, creating a
  simulated shadow. `softness = 6` makes the SDF rasterizer blur the edges.
- **What are hot/active effects?** Four overlay rects drawn on top of the background with
  per-corner alpha gradients. Hot = mouse hovering (white brightening on top-left, darkening
  on bottom-right). Active = mouse pressed (dark overlay, thicker edges). Each uses
  `background_color.a` to scale the effect intensity. The `active_destroyer_f` term suppresses
  hot effects while active (to avoid double-brightening).
- **Why did `#define function static` fail with "expected identifier or '(' before 'static'"
  at base_core.h:33:18 when the include chain looked fine?** Xlib.h:178 `int function;`
  (XGCValues) expanded to `int static;`. GCC reports macro-expansion parse errors at the macro
  DEFINITION site with its include chain — the error line was the definition, not the use.
  Bisect by content (`head -n N | gcc -x c -I src -`) to find the real trigger line.