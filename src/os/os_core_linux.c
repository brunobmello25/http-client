#include "os_core.h"
#include "os_gfx.h"

#include <X11/X.h>
#include <X11/Xlib.h>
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

u64 OS_PageSize(void) { return (u64)sysconf(_SC_PAGESIZE); }

OS_Handle OS_HandleFromPointer(void *p) {
	OS_Handle result = {0};
	result.u64[0] = (u64)p;
	return result;
}

void *OS_Reserve(u64 bytes) {
	u64 page = OS_PageSize();
	bytes = AlignPow2(bytes, page);
	void *ptr = mmap(0, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (ptr == MAP_FAILED)
		return 0;
	return ptr;
}

void OS_Commit(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	u64 offset = (u64)ptr % page;
	u64 aligned_ptr = (u64)ptr - offset;
	u64 aligned_bytes = bytes + offset;
	aligned_bytes = AlignPow2(aligned_bytes, page);
	mprotect((void *)aligned_ptr, aligned_bytes, PROT_READ | PROT_WRITE);
}

void OS_Decommit(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	u64 offset = (u64)ptr % page;
	u64 aligned_ptr = (u64)ptr - offset;
	u64 aligned_bytes = bytes + offset;
	aligned_bytes = AlignPow2(aligned_bytes, page);
	mprotect((void *)aligned_ptr, aligned_bytes, PROT_NONE);
}

void OS_Release(void *ptr, u64 bytes) {
	u64 page = OS_PageSize();
	bytes = AlignPow2(bytes, page);
	munmap(ptr, bytes);
}

void OS_PresentPixels(OS_Handle window_handle, void *pixels, i32 width,
					  i32 height) {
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

void OS_InitGfx(void) {
	// TODO: no-op for now
}

GC x11_create_gc(Display *display, int screen, int root) {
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

OS_Handle OS_WindowOpen(OS_WindowFlags flags, Vec2I64 size, String8 title) {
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

void OS_WindowClose(OS_Handle handle) {
	X11Window *window = (X11Window *)handle.u64[0];

	XFreeGC(window->display, window->gc);
	XDestroyWindow(window->display, window->window);
	XCloseDisplay(window->display);
}

OS_EventList OS_GetEvents(Arena *arena) {
	OS_EventList list = {};

	while (XPending(g_x11_window.display)) {
		XEvent event;
		XNextEvent(g_x11_window.display, &event);

		switch (event.type) {
		case KeyPress: {

			// FIXME: add the actual key pressed here
			KeySym sym = XLookupKeysym(&event.xkey, 0);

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

Vec2F32 OS_MouseFromWindow(OS_Handle handle) {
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

Rng2F32 OS_ClientRectFromWindow(OS_Handle handle) {
	X11Window *window = (X11Window *)handle.u64[0];

	Rng2F32 result = {0};
	result.min.x = 0;
	result.min.y = 0;
	result.max.x = window->width;
	result.max.y = window->height;
	return result;
}
