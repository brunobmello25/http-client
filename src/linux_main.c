#include "base/base.h"

#include <X11/X.h>
#include <X11/Xlib.h>
#include <err.h>   // TODO: remove this dependency
#include <stdio.h> // TODO: remove this dependency

#define WINDOW_X 500
#define WINDOW_Y 500
#define WINDOW_WIDTH 500
#define WINDOW_HEIGHT 500
#define WINDOW_BORDER 0

int main() {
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

  int window = XCreateWindow(
      display, root, WINDOW_X, WINDOW_Y, WINDOW_WIDTH, WINDOW_HEIGHT,
      WINDOW_BORDER, XDefaultDepth(display, screen), InputOutput,
      DefaultVisual(display, screen), attributes_mask, &window_attributes);
  XMapWindow(display, window);

  bool running = true;
  while (running) {
    XEvent event;
    XNextEvent(display,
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
