#include "../base/base_arena.h"
#include "../draw/draw_core.h"
#include "../os/os_core.h"
#include "../os/os_gfx.h"

#include "../base/base_arena.c"
#include "../base/base_command_line.c"
#include "../base/base_math.c"
#include "../base/base_string.c"
#include "../base/base_thread_ctx.c"
#include "../draw/draw_core.c"
#include "../font/font_core.c"
#include "../os/os_core_linux.c"
#include "../os/os_gfx.c"
#include "../renderer/software_renderer.c"
#include "../ui/ui_core.c"

#ifdef BUILD_INTERNAL
#include <dlfcn.h>	  // TODO: remove this dependency
#include <err.h>	  // TODO: remove this dependency
#include <sys/stat.h> // TODO: remove this dependency
#endif

// FIXME: temporarily moved this here to make it easier to test stuff
root_function void app_update_and_render(D_Bucket *bucket, i32 width,
										 i32 height) {
	// Rect 0: full-screen background (the renderer clears, but let's color it)
	D_Rect2D(R2F32P(0, 0, width, height),
			 .color = V4F32(0.08f, 0.08f, 0.10f, 1.0f), .radius = 0.0f,
			 .soft = 0.0f, .thickness = 0.0f);

	// Rect 1: a big rounded, fuzzy panel — exercises corner_radii + softness
	f32 margin = 100.0f;
	Rng2F32 cliprect = R2F32P(margin, margin, width - margin, height - margin);
	D_PushClip(cliprect);
	D_PushTransparency(0.5f);
	D_Rect2D(cliprect, .color = V4F32(0.85f, 0.50f, 0.18f, 1.0f),
			 .radius = 30.0f, .soft = 2.0f, .thickness = 0.0f);
	D_PopTransparency();

	// Rect 2: a small outlined box — exercises border_thickness
	D_Rect2D(R2F32P(250, 250, 500, 450), .color = V4F32(1.0f, 1.0f, 1.0f, 1.0f),
			 .radius = 10.0f, .soft = 1.0f, .thickness = 4.0f);

	D_PopClip();
}

int main() {
	/* PlatformWindow window = create_window(500, 500, 500, 500); */
	/**/
	/* R_Handle window_equip = R_WindowEquip(OS_HandleFromPointer(&window), */
	/* 									  window.width, window.height); */
	Vec2I64 window_size = V2I64(500, 500);
	OS_InitGfx();
	F_Init();
	OS_Handle handle = OS_WindowOpen(0, window_size, Str8Lit(""));
	R_Handle r_handle = R_WindowEquip(handle, window_size.x, window_size.y);

	Arena *frame_arena = ArenaAlloc(MB(1), MB(1));

	b32 running = 1;
	while (running) {
		OS_EventList os_event_list = OS_GetEvents(frame_arena);
		OS_Event *os_event = os_event_list.first;
		while (os_event != 0) {
			switch (os_event->kind) {
			case OS_EventKind_WindowClose: {
				running = 0;
			} break;

			case OS_EventKind_WindowLoseFocus:
			case OS_EventKind_Press:
			case OS_EventKind_Release:
			case OS_EventKind_Text:
			case OS_EventKind_Scroll:
			case OS_EventKind_DropFile: {
			} break;

			case OS_EventKind_Null:
			case OS_EventKind_COUNT: {
			} break;
			}

			os_event = os_event->next;
		}

		Rng2F32 rect = OS_ClientRectFromWindow(handle);

		// TODO: should we do this here?
		R_WindowStart(r_handle, rect.x1, rect.y1);

		R_BeginFrame();
		D_BeginFrame();
		D_Bucket *bucket = D_BucketMake(frame_arena);
		D_BucketScope(frame_arena, bucket) {
			app_update_and_render(bucket, rect.x1, rect.y1);
		}
		D_Submit(r_handle, bucket);
		R_WindowFinish(r_handle);
		D_EndFrame();
		R_EndFrame();

		ArenaClear(frame_arena);
	}

	ArenaRelease(frame_arena);
	R_WindowUnequip(handle, r_handle);
	OS_WindowClose(handle);

	return 0;
}
