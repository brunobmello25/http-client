#include "app.c"

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <stdlib.h>

#ifdef BUILD_INTERNAL
#include <dlfcn.h>	  // TODO: remove this dependency
#include <err.h>	  // TODO: remove this dependency
#include <sys/stat.h> // TODO: remove this dependency
#endif

typedef struct {
	Window window;
	Display *display;
	int screen;
	int root;
	Atom wm_delete_window;
	int width;
	int height;
	Visual *visual;
	int depth;
	GC gc;
	void *pixels;
} PlatformWindow;

typedef struct {
	AppUpdateAndRenderFn *update_and_render;
	void *handle;
	time_t modtime;
} AppCode;

internal_fn void reload_app(AppCode *app_code) {
	char *filename = "./app.so";

	struct stat file_stat;
	if (stat(filename, &file_stat) != 0) {
		err(1, "Failed to stat app.so\n");
	}

	if (app_code->modtime == file_stat.st_mtime) {
		return;
	}

	app_code->modtime = file_stat.st_mtime;

	if (app_code->handle) {
		dlclose(app_code->handle);
		app_code->update_and_render = NULL;
	}

	app_code->handle = dlopen(filename, RTLD_LAZY);
	if (!app_code->handle) {
		err(1, "Failed to load app.so: %s\n", dlerror());
	}

	app_code->update_and_render = (AppUpdateAndRenderFn *)dlsym(
		app_code->handle, "app_update_and_render");

	char *error = dlerror();
	if (error != NULL) {
		err(1, "Failed to load symbol: %s\n", error);
	}
}

internal_fn GC create_gc(Display *display, int screen, int root) {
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

internal_fn PlatformWindow create_window(int x, int y, int width, int height) {
	// TODO: handle remaining error cases here

	PlatformWindow result = {};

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
								   ButtonReleaseMask | ButtonReleaseMask |
								   KeyPressMask | StructureNotifyMask;

	int border = 0;
	Visual *visual = DefaultVisual(display, screen);
	int depth = XDefaultDepth(display, screen);
	int window =
		XCreateWindow(display, root, x, y, width, height, border, depth,
					  InputOutput, visual, attributes_mask, &window_attributes);
	XMapWindow(display, window);

	Atom wm_delete_window = XInternAtom(display, "WM_DELETE_WINDOW", false);

	XSetWMProtocols(display, window, &wm_delete_window, 1);

	result.display = display;
	result.screen = screen;
	result.root = root;
	result.window = window;
	result.wm_delete_window = wm_delete_window;
	result.width = width;
	result.height = height;
	result.visual = visual;
	result.depth = depth;

	result.gc = create_gc(display, screen, root);

	return result;
}

internal_fn void resize_backbuffer(PlatformWindow *window) {
	if (window->pixels) {
		free(window->pixels);
	}

	window->pixels = malloc(window->width * window->height * sizeof(u32));
}

void blit_backbuffer(PlatformWindow *window) {
	XImage img = {};
	img.width = window->width;
	img.height = window->height;
	img.format = ZPixmap;
	img.depth = window->depth;
	img.bits_per_pixel = sizeof(u32) * 8;
	img.red_mask = window->visual->red_mask;
	img.green_mask = window->visual->green_mask;
	img.blue_mask = window->visual->blue_mask;
	img.data = (char *)window->pixels;
	img.bytes_per_line = window->width * sizeof(u32);

	XPutImage(window->display, window->window, window->gc, &img, 0, 0, 0, 0,
			  img.width, img.height);
}

int main() {
	PlatformWindow window = create_window(500, 500, 500, 500);
	resize_backbuffer(&window);
	AppCode app = {};

	bool running = true;
	while (running) {
		reload_app(&app);
		while (XPending(window.display)) {
			XEvent event;
			XNextEvent(window.display, &event);

			switch (event.type) {
			case ButtonPress: {
			} break;
			case ButtonRelease: {
			} break;
			case KeyPress: {
				KeySym sym = XLookupKeysym(&event.xkey, 0);
				if (sym == XK_Escape) {
					running = false;
				}
			} break;
			case ConfigureNotify: {
				XConfigureEvent xce = event.xconfigure;

				if (xce.width != window.width || xce.height != window.height) {
					window.width = xce.width;
					window.height = xce.height;
					resize_backbuffer(&window);
				}
			} break;
			case ClientMessage: {
				if ((Atom)event.xclient.data.l[0] == window.wm_delete_window) {
					running = false;
				}
			} break;
			}
		}

		R_Rect2DInst rects[256];
#ifdef BUILD_INTERNAL
		if (app.update_and_render)
			app.update_and_render(rects, ArrayCount(rects), window.width,
								  window.height);
#else
		app_update_and_render(rects, ArrayCount(rects), window.width,
							  window.height);
#endif
		blit_backbuffer(&window);
	}

	XFreeGC(window.display, window.gc);
	XDestroyWindow(window.display, window.window);
	XCloseDisplay(window.display);

	return 0;
}

// TODO: move these OS functions to os layer as platform specific stuff

OS_Handle OS_HandleFromPointer(void *p) {
	OS_Handle result = {};
	result.u64[0] = (u64)p;
	return result;
}

void *OS_Reserve(u64 bytes) {
	// TODO: mmap
	void *result = calloc(1, bytes);
	return result;
}

void OS_Commit(void *ptr, u64 bytes) {
	// TODO: mmap
}

void OS_Release(void *ptr, u64 bytes) {
	// TODO: mmap
	free(ptr);
}

void OS_PresentPixels(OS_Handle window_handle, void *pixels, i32 width,
					  i32 height) {
	PlatformWindow *window = (PlatformWindow *)window_handle.u64[0];

	XImage img = {};
	img.width = window->width;
	img.height = window->height;
	img.format = ZPixmap;
	img.depth = window->depth;
	img.bits_per_pixel = sizeof(u32) * 8;
	img.red_mask = window->visual->red_mask;
	img.green_mask = window->visual->green_mask;
	img.blue_mask = window->visual->blue_mask;
	img.data = (char *)pixels;
	img.bytes_per_line = window->width * sizeof(u32);

	XPutImage(window->display, window->window, window->gc, &img, 0, 0, 0, 0,
			  img.width, img.height);
}
