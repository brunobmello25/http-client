#include "os_core.h"
#include "os_gfx.h"

#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/cursorfont.h>
#include <X11/keysym.h>
#include <sys/mman.h>
#include <unistd.h>

#ifdef BUILD_INTERNAL
#include <err.h>	// TODO: remove this dependency
#include <stdlib.h> // TODO: remove this dependency
#endif

typedef struct X11Window X11Window;
struct X11Window {
	Window window;
	Display *display;
	int screen;
	int root;
	Atom wm_delete_window;
	int x, y;
	int width;
	int height;
	Visual *visual;
	int depth;
	GC gc;
};

global X11Window g_x11_window = {0};
global Cursor g_x11_cursors[OS_CursorKind_COUNT] = {0};
global b32 g_x11_cursors_initialized = 0;

internal_function void x11_cursors_init(Display *display) {
	if (g_x11_cursors_initialized)
		return;

	g_x11_cursors[OS_CursorKind_Pointer] =
		XCreateFontCursor(display, XC_left_ptr);
	g_x11_cursors[OS_CursorKind_Hand] = XCreateFontCursor(display, XC_hand1);
	g_x11_cursors[OS_CursorKind_WestEast] =
		XCreateFontCursor(display, XC_sb_h_double_arrow);
	g_x11_cursors[OS_CursorKind_NorthSouth] =
		XCreateFontCursor(display, XC_sb_v_double_arrow);
	g_x11_cursors[OS_CursorKind_NorthEastSouthWest] =
		XCreateFontCursor(display, XC_top_right_corner);
	g_x11_cursors[OS_CursorKind_NorthWestSouthEast] =
		XCreateFontCursor(display, XC_top_left_corner);
	g_x11_cursors[OS_CursorKind_AllCardinalDirections] =
		XCreateFontCursor(display, XC_fleur);
	g_x11_cursors[OS_CursorKind_IBar] = XCreateFontCursor(display, XC_xterm);
	g_x11_cursors[OS_CursorKind_Blocked] = XCreateFontCursor(display, XC_cross);
	g_x11_cursors[OS_CursorKind_Loading] = XCreateFontCursor(display, XC_watch);
	g_x11_cursors[OS_CursorKind_Pan] = XCreateFontCursor(display, XC_fleur);

	g_x11_cursors_initialized = 1;
}

root_function u64 OS_PageSize(void) { return (u64)sysconf(_SC_PAGESIZE); }

root_function OS_Handle OS_HandleFromPointer(void *p) {
	OS_Handle result = {0};
	result.u64[0] = (u64)p;
	return result;
}

root_function void *OS_Reserve(u64 bytes) {
	u64 page = OS_PageSize();
	bytes = AlignPow2(bytes, page);
	void *ptr = mmap(0, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (ptr == MAP_FAILED)
		return 0;
	return ptr;
}

root_function void OS_Commit(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	u64 offset = (u64)ptr % page;
	u64 aligned_ptr = (u64)ptr - offset;
	u64 aligned_bytes = bytes + offset;
	aligned_bytes = AlignPow2(aligned_bytes, page);
	mprotect((void *)aligned_ptr, aligned_bytes, PROT_READ | PROT_WRITE);
}

root_function void OS_Decommit(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	u64 offset = (u64)ptr % page;
	u64 aligned_ptr = (u64)ptr - offset;
	u64 aligned_bytes = bytes + offset;
	aligned_bytes = AlignPow2(aligned_bytes, page);
	mprotect((void *)aligned_ptr, aligned_bytes, PROT_NONE);
}

root_function void OS_Release(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	bytes = AlignPow2(bytes, page);
	munmap(ptr, bytes);
}

root_function void OS_PresentPixels(OS_Handle window_handle, void *pixels,
									i32 width, i32 height) {
	X11Window *window = (X11Window *)window_handle.u64[0];

	XImage img = {0};
	img.width = width;
	img.height = height;
	img.format = ZPixmap;
	img.depth = window->depth;
	img.bits_per_pixel = sizeof(u32) * 8;
	img.red_mask = window->visual->red_mask;
	img.green_mask = window->visual->green_mask;
	img.blue_mask = window->visual->blue_mask;
	img.data = (char *)pixels;
	img.bytes_per_line = width * sizeof(u32);

	XPutImage(window->display, window->window, window->gc, &img, 0, 0, 0, 0,
			  width, height);
}

root_function void OS_InitGfx(void) {
	// TODO: no-op for now
}

root_function GC x11_create_gc(Display *display, int screen, int root) {
	GC gc;
	XGCValues xgcv;
	u64 value_mask;
	int line_width = 4;

	xgcv.line_style = LineSolid;
	xgcv.line_width = line_width;
	xgcv.cap_style = CapButt;
	xgcv.join_style = JoinMiter;
	xgcv.fill_style = FillSolid;
	xgcv.foreground = BlackPixel(display, screen);
	xgcv.background = WhitePixel(display, screen);

	value_mask = GCLineStyle | GCLineWidth | GCCapStyle | GCJoinStyle |
				 GCFillStyle | GCForeground | GCBackground;

	gc = XCreateGC(display, root, value_mask, &xgcv);

	return gc;
}

root_function OS_Handle OS_WindowOpen(OS_WindowFlags flags, Vec2I64 size,
									  String8 title) {
	// TODO: handle remaining error cases here

	Display *display = XOpenDisplay(NULL);
	if (display == NULL) {
		err(1, "Can't open display");
	}

	int screen = DefaultScreen(display);
	int root = RootWindow(display, screen);

	XSetWindowAttributes window_attributes;
	u64 attributes_mask = CWBackPixel | CWBorderPixel | CWEventMask;
	window_attributes.background_pixel = WhitePixel(display, screen);
	window_attributes.border_pixel = BlackPixel(display, screen);
	window_attributes.event_mask = Button1MotionMask | ButtonPressMask |
								   ButtonReleaseMask | KeyPressMask |
								   StructureNotifyMask;

	int border = 0;
	// TODO: hardcoded position
	int x = 500, y = 500, width = size.x, height = size.y;

	Visual *visual = DefaultVisual(display, screen);
	int depth = XDefaultDepth(display, screen);
	int window =
		XCreateWindow(display, root, x, y, width, height, border, depth,
					  InputOutput, visual, attributes_mask, &window_attributes);
	XMapWindow(display, window);
	XFlush(display);

	x11_cursors_init(display);

	Atom wm_delete_window = XInternAtom(display, "WM_DELETE_WINDOW", 0);

	XSetWMProtocols(display, window, &wm_delete_window, 1);

	g_x11_window.display = display;
	g_x11_window.screen = screen;
	g_x11_window.root = root;
	g_x11_window.window = window;
	g_x11_window.wm_delete_window = wm_delete_window;
	g_x11_window.width = width;
	g_x11_window.height = height;
	g_x11_window.x = x;
	g_x11_window.y = y;
	g_x11_window.visual = visual;
	g_x11_window.depth = depth;

	g_x11_window.gc = x11_create_gc(display, screen, root);

	return OS_HandleFromPointer(&g_x11_window);
}

root_function void OS_WindowClose(OS_Handle handle) {
	X11Window *window = (X11Window *)handle.u64[0];

	XFreeGC(window->display, window->gc);
	XDestroyWindow(window->display, window->window);
	XCloseDisplay(window->display);
}

root_function OS_EventList OS_GetEvents(Arena *arena) {
	OS_EventList list = {};

	while (XPending(g_x11_window.display)) {
		XEvent event;
		XNextEvent(g_x11_window.display, &event);

		switch (event.type) {
		case KeyPress: {

			// FIXME: add the actual key pressed here
			KeySym sym = XLookupKeysym(&event.xkey, 0);
			UNUSED sym;

			OS_Event *os_event = PushStruct(arena, OS_Event);
			os_event->kind = OS_EventKind_Press;
			os_event->window = OS_HandleFromPointer(&g_x11_window);
			QueuePush(list.first, list.last, os_event);
			list.count++;
		} break;
		case ConfigureNotify: {
			XConfigureEvent xce = event.xconfigure;

			g_x11_window.width = xce.width;
			g_x11_window.height = xce.height;
			g_x11_window.x = xce.x;
			g_x11_window.y = xce.y;

			// TODO: maybe windowstart isn't the best name
			// FIXME: should we start renderer here?
			/* R_WindowStart(window_equip, window.width, window.height); */
		} break;

		case ClientMessage: {
			if ((Atom)event.xclient.data.l[0] ==
				g_x11_window.wm_delete_window) {

				OS_Event *os_event = PushStruct(arena, OS_Event);
				os_event->kind = OS_EventKind_WindowClose;
				os_event->window = OS_HandleFromPointer(&g_x11_window);
				QueuePush(list.first, list.last, os_event);
				list.count++;
			}
		} break;
		}
		// FIXME: Missing events — ButtonPress, ButtonRelease, KeyRelease are
		// not handled. Only KeyPress and ClientMessage are mapped to OS_Events.
	}

	return list;
}

root_function Vec2F32 OS_MouseFromWindow(OS_Handle handle) {
	X11Window *window = (X11Window *)handle.u64[0];

	Vec2F32 result = {0};

	Window root_return, child_return;
	i32 root_x, root_y, win_x, win_y;
	u32 mask_return;
	b32 query_result = XQueryPointer(window->display, window->root,
									 &root_return, &child_return, &root_x,
									 &root_y, &win_x, &win_y, &mask_return);
	if (query_result) {
		result.x = win_x;
		result.y = win_y;
	}

	return result;
}

root_function Rng2F32 OS_ClientRectFromWindow(OS_Handle handle) {
	X11Window *window = (X11Window *)handle.u64[0];

	Rng2F32 result = {0};
	result.min.x = 0;
	result.min.y = 0;
	result.max.x = window->width;
	result.max.y = window->height;
	return result;
}

root_function b32 OS_HandleMatch(OS_Handle a, OS_Handle b) {
	return a.u64[0] == b.u64[0];
}

root_function void OS_SetCursor(OS_CursorKind kind) {
	X11Window *window = (X11Window *)(&g_x11_window);

	if (!g_x11_cursors_initialized)
		x11_cursors_init(window->display);

	if (kind == OS_CursorKind_Hidden || kind == OS_CursorKind_Null) {
		XUndefineCursor(window->display, window->window);
	} else {
		XDefineCursor(window->display, window->window, g_x11_cursors[kind]);
	}

	XFlush(window->display);
}

root_function OS_CursorKind OS_CursorKindFromResizeSides(Side x, Side y) {
	OS_CursorKind kind = OS_CursorKind_Pointer;

	if (x != Side_Invalid && y == Side_Invalid) {
		kind = OS_CursorKind_WestEast;
	} else if (x == Side_Invalid && y != Side_Invalid) {
		kind = OS_CursorKind_NorthSouth;
	} else if (x == Side_Min && y == Side_Min) {
		kind = OS_CursorKind_NorthWestSouthEast;
	} else if (x == Side_Min && y == Side_Max) {
		kind = OS_CursorKind_NorthEastSouthWest;
	} else if (x == Side_Max && y == Side_Min) {
		kind = OS_CursorKind_NorthEastSouthWest;
	} else if (x == Side_Max && y == Side_Max) {
		kind = OS_CursorKind_NorthWestSouthEast;
	}

	return kind;
}

root_function f32 OS_DPIFromWindow(OS_Handle handle) {
	X11Window *window = (X11Window *)handle.u64[0];
	Display *display = window->display;
	int screen = window->screen;

	int width_mm = DisplayWidthMM(display, screen);
	int height_mm = DisplayHeightMM(display, screen);
	int width_px = DisplayWidth(display, screen);
	int height_px = DisplayHeight(display, screen);

	if (width_mm > 0 && height_mm > 0) {
		f32 dpi_x = (f32)width_px / (width_mm / 25.4f);
		f32 dpi_y = (f32)height_px / (height_mm / 25.4f);
		return (dpi_x + dpi_y) * 0.5f;
	}
	return 96.0f; // fallback
}
