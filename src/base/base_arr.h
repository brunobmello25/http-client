#ifndef BASE_DA_H
#define BASE_DA_H

#include <stdlib.h>

#define ARR_INITIAL_CAPACITY 128

#define arr_init(arr, c)                                                                                    \
	do {                                                                                                    \
		if((arr)->capacity == 0) {                                                                          \
			(arr)->capacity = c;                                                                            \
			(arr)->items = malloc(sizeof(*(arr)->items) * (arr)->capacity);                                 \
		}                                                                                                   \
	} while(0);

#define arr_push(arr, item)                                                                                 \
	do {                                                                                                    \
		if((arr)->length >= (arr)->capacity) {                                                              \
			(arr)->capacity = (arr)->capacity > 0 ? (arr)->capacity * 1.5 : ARR_INITIAL_CAPACITY;           \
			(arr)->items = realloc((arr)->items, (arr)->capacity);                                          \
		}                                                                                                   \
		(arr)->items[(arr)->length++] = item;                                                               \
	} while(0);

#endif
