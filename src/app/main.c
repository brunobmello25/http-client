#include "../base/base_arena.h"
#include "../draw/draw_core.h"
#include "../os/os_core.h"
#include "../os/os_gfx.h"
#include "../ui/ui_core.h"
#include "../ui/ui_draw.h"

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
#include "../ui/ui_draw.c"

#ifdef BUILD_INTERNAL
#include <dlfcn.h>	  // TODO: remove this dependency
#include <err.h>	  // TODO: remove this dependency
#include <sys/stat.h> // TODO: remove this dependency
#endif

// FIXME: temporarily moved this here to make it easier to test stuff
root_function void app_update_and_render(Arena *frame_arena, D_Bucket *bucket,
										 i32 width, i32 height) {
	/* // Rect 0: full-screen background (the renderer clears, but let's color
	 * it) */
	/* D_Rect2D(R2F32P(0, 0, width, height), */
	/* 		 .color = V4F32(0.08f, 0.08f, 0.10f, 1.0f), .radius = 0.0f, */
	/* 		 .soft = 0.0f, .thickness = 0.0f); */
	/**/
	/* // Rect 1: a big rounded, fuzzy panel — exercises corner_radii + softness
	 */
	/* f32 margin = 100.0f; */
	/* Rng2F32 cliprect = R2F32P(margin, margin, width - margin, height -
	 * margin); */
	/* D_PushClip(cliprect); */
	/* D_PushTransparency(0.5f); */
	/* D_Rect2D(cliprect, .color = V4F32(0.85f, 0.50f, 0.18f, 1.0f), */
	/* 		 .radius = 30.0f, .soft = 2.0f, .thickness = 0.0f); */
	/* D_PopTransparency(); */
	/**/
	/* // Rect 2: a small outlined box — exercises border_thickness */
	/* D_Rect2D(R2F32P(250, 250, 500, 450), .color =
	 * V4F32(1.0f, 1.0f, 1.0f, 1.0f), */
	/* 		 .radius = 10.0f, .soft = 1.0f, .thickness = 4.0f); */
	/**/
	/* D_PopClip(); */

	UI_BeginFrame(V2I64(width, height));
	UI_BeginBuild(frame_arena, V2I64(width, height));

	// --- Test UI tree ---
	UI_Box *root = UI_Root();

	UI_Parent(root)
		UI_Flags(UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder |
				 UI_BoxFlag_DrawHotEffects | UI_BoxFlag_DrawActiveEffects)
			UI_BackgroundColor(V4F32(0.2f, 0.2f, 0.25f, 1.0f))
				UI_BorderColor(V4F32(0.5f, 0.5f, 0.6f, 1.0f))
					UI_CornerRadius00(8.0f)
						UI_PrefSize(Axis2_X, UI_Pixels(300, 0))
							UI_PrefSize(Axis2_Y, UI_Pixels(200, 0)) {
		UI_Box *panel = UI_BoxMake(UI_KeyFromString(Str8Lit("panel")), 0);

		UI_Parent(panel)
			UI_Flags(UI_BoxFlag_DrawBackground | UI_BoxFlag_DrawBorder |
					 UI_BoxFlag_DrawHotEffects | UI_BoxFlag_DrawActiveEffects |
					 UI_BoxFlag_Clickable | UI_BoxFlag_Hoverable)
				UI_BackgroundColor(V4F32(0.3f, 0.3f, 0.35f, 1.0f))
					UI_BorderColor(V4F32(0.6f, 0.6f, 0.7f, 1.0f))
						UI_CornerRadius00(4.0f)
							UI_PrefSize(Axis2_X, UI_Pixels(120, 0))
								UI_PrefSize(Axis2_Y, UI_Pixels(40, 0)) {
			UI_Box *btn = UI_BoxMake(UI_KeyFromString(Str8Lit("button")), 0);
			UNUSED btn;
		}
	}

	UI_EndBuild();
	UI_Draw();
	UI_EndFrame();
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
			app_update_and_render(frame_arena, bucket, rect.x1, rect.y1);
		}
		D_Submit(r_handle, bucket);
		R_WindowFinish(r_handle);
		D_EndFrame();
		R_EndFrame();

		ArenaClear(frame_arena);
	}

	UI_StateRelease(UI_SelectedState());

	ArenaRelease(frame_arena);
	R_WindowUnequip(handle, r_handle);
	OS_WindowClose(handle);

	return 0;
}
