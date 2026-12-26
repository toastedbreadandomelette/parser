#include "../include/arena.h"
#include "./test_util.h"
#include <stdlib.h>
#include <stdint.h>

int main () {
  // First test.
  {
    arena_t arena = create_arena(1024);
    // Adding multiple uint32_t values;
    for (uint32_t i = 0; i < 2048; ++i) {
      arena_ptr_t ptr = allocate(&arena, sizeof(i));
      void *actual_ptr = get_ptr_from_arena_ptr_t(&arena, ptr);
      memcpy(actual_ptr, &i, sizeof(i));
    }

    ASSERT(arena.offset == 2048 * 4);
    ASSERT(arena.capacity == 2048 * 4);

    uint32_t *ptr = (uint32_t*)arena.ptr;
    for (size_t i = 0; i < 2048; ++i) {
      ASSERT(ptr[i] == i);
    }

    free_arena(&arena);
  }
  return 0;
}
