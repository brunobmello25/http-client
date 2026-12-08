#ifndef APP_H
#define APP_H

typedef struct {
} AppState;

#define APP_LOOP(name) \
	void name()
typedef APP_LOOP(app_loop_fn);
extern APP_LOOP(app_loop);

#endif
