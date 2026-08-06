#include "base/base.h"

#include <X11/Xlib.h>
#include <err.h>   // TODO: remove this dependency
#include <stdio.h> // TODO: remove this dependency

typedef struct {
  int window;
  Display *display;
  int screen;
  int root;
} AppWindow;

internal_fn AppWindow create_window(int x, int y, int width, int height) {
  // TODO: handle remaining error cases here

  AppWindow result = {};

  Display *display = XOpenDisplay(NULL);
  if (display == NULL) {
    err(1, "Can't open display");
  }

  int screen = DefaultScreen(display);
  int root = RootWindow(display, screen);

  int border_color = BlackPixel(display, screen);
  int background_color = WhitePixel(display, screen);

  XSetWindowAttributes window_attributes;
  u64 attributes_mask = CWBackPixel | CWBorderPixel | CWEventMask;
  window_attributes.background_pixel = XWhitePixel(display, screen);
  window_attributes.border_pixel = XBlackPixel(display, screen);
  window_attributes.event_mask =
      Button1MotionMask | ButtonPressMask | ButtonReleaseMask | KeyPressMask;

  int border = 0;
  int window = XCreateWindow(display, root, x, y, width, height, border,
                             XDefaultDepth(display, screen), InputOutput,
                             DefaultVisual(display, screen), attributes_mask,
                             &window_attributes);
  XMapWindow(display, window);

  result.display = display;
  result.screen = screen;
  result.root = root;
  result.window = window;

  return result;
}

int main() {
  AppWindow window = create_window(500, 500, 500, 500);

  bool running = true;
  while (running) {
    XEvent event;
    XNextEvent(window.display,
               &event); // TODO: this is blocking. should guard with XPending

    switch (event.type) {
    case ButtonPress: {
      running = false;
    } break;
    }
  }

  // TODO: teardown job here

  return 0;
}
