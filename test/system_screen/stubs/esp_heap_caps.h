#ifndef SYSTEM_SCREEN_TEST_HEAP_CAPS_H
#define SYSTEM_SCREEN_TEST_HEAP_CAPS_H

#include <stddef.h>

#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
inline size_t heap_caps_get_largest_free_block(int) { return 0; }

#endif
