# CONTEXT.md — HTTP Client: Renderer & UI

> Session memory passed between sessions for a long-running project (not for reading).
> C / Linux / X11 personal HTTP client, a learning project modeled on Ryan Fleury's
> Digital Grove (root_basic/, vendored as reference). Pipeline: software renderer now →
> define OS/platform abstraction → GPU backend behind the same render API.
>
> Last updated: 2026-08-15. Steps A/B/C + C1/C2 DONE. **D.2 IN PROGRESS** (C2 commits
> a29635e/6826289; contract c590352; helpers COMMITTED adc6a6c "R_PassListPush and
> R_BatchListPush" on top of 15870ce). **R_WindowFinish ported (UNCOMMITTED, working tree):
> passes→groups→batches walk DONE — structure reviewed CORRECT** (walk order, instance stride
> via batch->value, present at end). **2 review gaps OPEN**: (1) per-group scissor
> (`batchgroup_node->params.clip`) NOT applied — pixel bounds clamp to window only, so clip
> dies once the bake is ripped out (d3d11 ref render_d3d11.c:946-949); (2) group transparency
> NOT in src_a (`cover*color.a`, must be `*group->params.transparency`; bake at draw_core.c:40
> still multiplies color.a, so the factor must land WITH the bake removal to avoid double
> alpha). **Next session: apply group scissor + transparency factor in R_WindowFinish, then
> the no-bake stack-generation grouping in draw_core.h/.c.**
> **NOTE: `--build-platform` DOES NOT COMPILE** (draw_core.c:64 old 3-arg Submit call). Plain
> `./build.sh` (app.so only) still passes — app.c untouched.

## 1. How we work (RULES — read first)

- **HARD RULE: the assistant NEVER writes code, files, or runs build/editing commands.**
  Non-negotiable, applies in build mode too. Assistant reads/explains/plans/reviews; the
  USER types all code. Assistant says *what* to type, then reviews the user's edit by reading
  files after each step.
- **Usage-first**: write helpers only at the exact moment their first caller lands (no
  plumbing ahead of use).
- **Build**: `build.sh` compiles ONE TU — `gcc src/linux_main.c -g -Wall -lX11 -lm
  -export-dynamic` → `data/app` (`-lm` = Step C, libm for sqrtf/fabsf/floorf/ceilf;
  `-export-dynamic` = C1, hot-reload binding). Every `.c` is `#include`'d into linux_main.c
  (Ryan-style single TU). `compile_flags.txt` = `-g -Wall -DBUILD_INTERNAL -DBUILD_HOT_RELOAD
  -Wno-initializer-overrides` (clangd's name for `-Woverride-init`; gcc 11.4 silently accepts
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
Step D.5 splits it.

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
- **internal_fn** = `static`. **Assert(expr)** = debug-only crash (`BUILD_INTERNAL`). `-Wall`
  does NOT flag unused function params (only unused locals/statics).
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

## 4. Current file state

```
src/
base/base_core.h          # types, Corner, array/memory wrappers, AlignPow2/Of, Min/Max/Clamp,
                          #   KB/MB/GB/TB, DeferLoop (user's spelling). NO vec types.
base/base_math.h/.c       # Vec2F32/Vec4F32/Rng2F32 DEFINED HERE + V2F32/V4F32, vec ops,
                          #   Vec4F32Add/Scale (for the blend), R2F32P (USER'S spelling, not
                          #   Rng2F32P), Rng2F32Intersect (RAW max/min, no emptiness check;
                          #   DEVIATION: in base_math per Ryan's Intersection2F32 base_math.c:835
                          #   — cross-layer consumers in ui/ui_draw.c:168 + ui/ui_core.c:1598).
base/base_arena.h/.c      # Arena+Temp, Alloc/Release/Push/PushNonZero/PopTo/Pop/Clear,
                          #   PushArray + PushArrayNonZero (15870ce). Zero-by-default push
                          #   (§5.9). Backed by OS_Reserve/Commit/Release. ArenaPop =
                          #   Ryan's rewind-by-amount (base_arena.c:196-205), our single-block
                          #   port: offset arithmetic + amt<pos_old clamp, no block release.
                          #   First caller = R_BatchListPush probe rewind.
linux_main.c              # 5 OS funcs at bottom (HandleFromPointer, Reserve=calloc, Commit=no-op,
                          #   Release=free, PresentPixels=XImage) + user's TODO "move to os layer"
                          #   (D.5). Frame loop is Ryan's shape; D_BeginFrame/D_EndFrame called;
                          #   includes "draw/draw_core.c"; BUILD_HOT_RELOAD → dlopen(app.so) else
                          #   static call.
os/os_core.h              # LOCKED: OS_Handle(u64[1]), Reserve/Commit/Release, PresentPixels.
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
                          #   render_core.c:85-124 (LANDED, adc6a6c). R_WindowFinish (UNCOMMITTED):
                          #   passes→groups→batches→instances walk DONE (structure CORRECT), but
                          #   group clip/transparency NOT applied — 2 review gaps OPEN (§6).
app.h / app.c             # `void app_update_and_render(D_Bucket *, i32 w, i32 h)`. 3 rects speak
                          #   ONLY D_Rect2D (bg dark; orange panel r30 s2; white outlined box).
                          #   C2 PROOF: panel wrapped in D_PushTransparency(0.5f)/Pop; box in
                          #   D_PushClipRect(panel_rect)/Pop.
draw/draw_core.h          # (USER RENAMED from plan's draw.h, mirrors ui_core.h/renderer_core.h)
                          #   D_Bucket{rects,rect_count,rect_capacity}, D_RectParams (4-name
                          #   unions: corner_radius/radius/corner/r, border_thickness/border/
                          #   thickness/t, softness/soft/s), D_CTX{active_bucket/arena,
                          #   clip_rects[16]+top, transparency_stack[16]+top}, extern d_ctx
                          #   (TODO not global), D_BucketMake/PushBucket(Arena*,D_Bucket*)/
                          #   PopBucket/D_BucketScope(arena,bucket), D_Rect2D_+macro
                          #   (default {{1,1,1,1}}), D_BeginFrame/EndFrame/Submit, clip trio +
                          #   transparency trio (external linkage for app.so binding).
draw/draw_core.c          # d_ctx global; BucketMake cap=256 EXPLICIT (arena zeroes); PushBucket
                          #   sets ctx; PopBucket NULLs; D_Rect2D_ = THE BAKE (see §6);
                          #   BeginFrame resets stack tops; Submit STILL calls OLD
                          #   R_WindowSubmit(rects,count) → --build-platform compile error.
                          #   Compiled INTO PLATFORM TU ONLY (hot-reload wrinkle).
```

### Locked interfaces

```c
// os/os_core.h
OS_Handle OS_HandleFromPointer(void *p);
void *OS_Reserve(u64 bytes);            // calloc for now; // TODO(mmap)
void   OS_Commit(void *ptr, u64 bytes); // no-op with calloc
void   OS_Release(void *ptr, u64 bytes);// free(ptr) today
void   OS_PresentPixels(OS_Handle window, void *pixels, i32 width, i32 height);

// renderer.h — no pixels, no backbuffer
R_Handle R_WindowEquip(OS_Handle window, i32 width, i32 height);
void     R_WindowUnequip(OS_Handle window, R_Handle equip);
void     R_BeginFrame(void); void R_EndFrame(void);
void     R_WindowStart(R_Handle equip, i32 width, i32 height);   // resize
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
6. **Arena: minimal single-block** for now (no chaining/paging yet).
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

## 6. Status

- **C1 DONE** (5c65d48 "draw layer"): draw layer end-to-end. app.c speaks only `D_Rect2D`, loop
  is Ryan's shape, `-export-dynamic`. Same pixels as 394aea8, zero warnings. Seam landed.
- **C2 DONE** (2026-08-13; commits a29635e "wip: clip rects", 6826289 "better example",
  1b90e8a "add todo"): clip + transparency stacks + **the bake** in `D_Rect2D_`: guard
  `clip_rect_top > 0` → `rect = Rng2F32Intersect(rect, D_TopClipRect())`, cull `return` when
  `x0 >= x1 || y0 >= y1` BEFORE `rect_count++`; multiply LOCAL `color.a *= D_TopTransparency()`.
  All 4 review fixes landed: `D_TopClipRect` empty-stack identity = `R2F32P(-1e30f,-1e30f,1e30f,1e30f)`
  (NOT `FLT_MIN` — a tiny positive, not a large negative); `D_PushClipRect`/`D_PushTransparency`
  cap asserts (16/16); `D_PopClipRect`/`D_PopTransparency` clamp at 0. `D_TopTransparency` empty
  stack → `1.0f` (it's a MULTIPLIER; 0 would zero every alpha). DoD MET: box (250,250)→(500,450)
  clipped by panel (100,100)→(400,400) → chopped at 400,400; panel at 0.5 alpha over dark bg.
  Proof is size-dependent (resize >~600×550 → box fits inside panel → clip invisible). Sanity:
  bake with empty/identity stacks is a no-op.
- **ACCEPTED DEVIATION (user decision)**: bake yields **"styled" clips** — geometry is
  truncated but KEEPS its own radius/softness/border, so the rasterizer styles the new cut edges
  (white box shows a rounded border at the clip line, not a hard 90° scissor cut). Kept
  intentionally; proper scissor clipping (geometry untouched, cut in screen space) is D.2's
  convergence target (`batch_group->params.clip`, root_basic draw.c:333).
- **D.2 IN PROGRESS** (2026-08-13; commit c590352 "renderer contract definition"): renderer.h
  contract landed — R_Batch/R_BatchList/R_BatchGroup2D(Params/Node/List)/R_Pass(Params_UI/
  Node/List) types, R_PassListPush + R_BatchListPush decls, R_WindowSubmit(R_Handle,R_PassList*).
  Review catches landed: `fist`→`first` typo; R_BatchListPush returns `void *` = new INSTANCE,
  NOT `R_Batch *`.
- **D.2 HELPERS LANDED + 3 REVIEW CATCHES CLOSED** (2026-08-14; on top of 15870ce "wip -
  R_BatchListPush", NOT yet committed): ArenaPop added to base_arena.h/.c (Ryan port, §5.13);
  PushArrayNonZero macro added; R_SoftwareWindow dropped rects/rect_count → R_PassList *passes;
  R_WindowSubmit body matches new signature. (1) R_PassListPush NOW node-first
  (software_renderer.c:200-224): `node = PushStruct(arena, R_PassNode); pass = &node->v` — no
  standalone R_Pass, no `node->v = *pass` copy; returns the LINKED pass. (2) R_BatchListPush
  NOW FULL (software_renderer.c:226-268): probe via ArenaPush, grow-in-place
  (instance_capacity+1/byte_capacity+=size), else ArenaPop + new R_Batch (PushStruct) + value =
  PushArrayNonZero(u8, instance_size*capacity) + NEW BATCH LINKED into list (first/last +
  batch_count++) — the linking was a review catch; then result = value + instance_count*
  instance_size, bumps batch+list instance/byte counts. Matches render_core.c:85-124.
  (3) corrupt paste-escape comment (`[27;5;106~`) scrubbed. VERIFIED: `gcc -fsyntax-only -I src
  src/linux_main.c -Wall` — both helpers clean; only the two KNOWN Phase 2/3 errors remain.
- **R_WINDOWFINISH PORTED (2026-08-15; UNCOMMITTED working tree)**: passes→groups→batches→
  instances walk DONE — pass_node → switch kind → batchgroup_node (params_ui->rects) → batch
  (batches.first) → rect_index over batch->instance_count, instance = ((R_Rect2DInst*)
  batch->value) + rect_index. Rasterizer body unchanged, present at end. Structure reviewed
  CORRECT. **2 REVIEW GAPS OPEN**: (1) per-group scissor NOT applied — pixel bounds still clamp
  to window only (software_renderer.c:132-135), must ALSO clamp to batchgroup_node->params.clip
  (d3d11 ref render_d3d11.c:946-949: Min/Max of clip.x0/x1, clamped to [0,0,width,height]);
  clip currently still works ONLY via the C2 bake — removing the bake (next stage) kills clip
  silently; (2) group transparency NOT in src_a — src_a = cover*color.a (line 186) must be
  cover*color.a*batchgroup_node->params.transparency; bake at draw_core.c:40 still multiplies
  color.a, so the factor must land WITH the bake removal (double-alpha between the two).
  Minor notes: rect_index i32 vs u64 instance_count — no -Wall warning in C (sign-compare is
  -Wextra), harmless; no NULL guard on sw_window->passes — fine (Submit always precedes Finish).
  **NEXT**: apply group scissor + transparency in R_WindowFinish, then the no-bake
  stack-generation grouping in draw_core.h/.c (D_Bucket{passes,current_stack_gen,
  last_cmd_stack_gen}; D_Push/Pop* bump gen; D_Rect2D_ opens a new group on gen change
  snapshotting clip+transparency; D_Submit → R_WindowSubmit(equip, &bucket->passes); fixes
  draw_core.c:64 old 3-arg call → --build-platform compiles again).

### Next: D.2 — growable batches/passes + Ryan's stack-generation model

Rip out the bake; store instances RAW; group by state via `bucket->current_stack_gen !=
last_cmd_stack_gen` (draw.c:325-345); clip as per-batch-group scissor, transparency as blend
factor. Growable arrays via `R_BatchListPush` (render_core.c:86-124).

Then: `ui/` layer port (ui_draw.c already written against `D_*`); GPU backend behind the same
`renderer.h`; real `os/` layer (window/events/input/memory/present) — Step D.5 splits
linux_main.c; arena upgrades when `OS_Reserve` → real mmap reserve/commit (lazy page-commit
branch, chaining, `OS_Release`/`ArenaRelease`, `_Thread_local` scratch arenas).

## 7. TODOs

- `(arena)` rects from PushArray(frame_arena) per frame — DONE
- `(chain)` single-block → chaining; `(paging)` commit-tracking branch — re-add on upgrade
- `(OS_Release)` DONE all 3 layers (decl os_core.h, used ArenaRelease, impl free())
- `(renderer)` software_renderer.c self-includes base_arena.h; R_WindowStart stores buffer + Assert — DONE
- `(rasterizer)` R_WindowFinish complete — DONE
- `(OS_layer)` user marker linux_main.c:221 → Step D.5
- `(reserve)` R_WindowEquip lacks `Assert(pixels != NULL)` (add to match R_WindowStart)
- `(reserve-first)` R_WindowStart releases OLD pixels before reserving NEW (user comment
  lines 66-68); reserve-first is the safer habit
- `(mmap)` OS_Reserve/Commit/Release → real mmap/munmap
- `(gradient)` per-corner color lerp (uses colors[0] today)
- `(transform)` D_PushTransform/Top deferred — rect→quad needs rasterizer work
- `(C2/C2b)` bake + identity guard + cap asserts + pop clamps + transparency stack — DONE
- `(D.2)` base_arena.h: PushArrayNoZero macro — DONE (15870ce; user's spelling `PushArrayNonZero`,
  consistent with ArenaPushNonZero)
- `(D.2)` base_arena.h/.c: ArenaPop (rewind-by-amount) — DONE (15870ce, §5.13)
- `(D.2)` software_renderer.c: R_PassListPush node-first + return &node->v — DONE (2026-08-14);
  R_BatchListPush full port (probe/grow/new-batch/LINK/counters — render_core.c:85-124) — DONE;
  scrub corrupt paste-escape comment — DONE; R_WindowFinish passes→groups→batches walk — DONE
  (UNCOMMITTED; structure CORRECT); per-group scissor + transparency factor in R_WindowFinish
  — pending (2 review gaps, §6)
- `(D.2)` draw_core.h/.c: no-bake stack-generation grouping (D_Bucket passes + stack gens);
  D_Submit → R_WindowSubmit(equip, &bucket->passes) — pending
- `(build)` -lm — DONE; `(hot_reload)` -export-dynamic — DONE; `(macro_default)` {{1,1,1,1}} —
  DONE; `(bucket_scope)` D_BucketScope(arena,bucket) — DONE
- `(study)` software_renderer.c:135-137 "estudar melhor essa etapa de rasterization"
- `ditch libc` (err.h/stdio.h/stdlib.h/string.h deps in base/linux)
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
- **Is the rounded border at the clip line intentional?** No — bake artifact. Truncated geometry
  keeps its styling; the rasterizer styles the new cut edges. Ryan's scissor is always a hard
  90° cut. Accepted until D.2 scissor convergence.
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