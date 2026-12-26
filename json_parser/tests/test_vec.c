#include "../include/vec.h"
#include "./test_util.h"
#include <stdlib.h>
#include <stdint.h>

typedef struct {
  size_t value;
  double fvalue;
} custom_t;

int main () {
  // First test.
  {
    vec_t arr = create_vec(64, sizeof(int));
    // Adding multiple uint32_t values;
    for (uint32_t i = 0; i < 2048; ++i) {
      append(&arr, &i);
    }

    ASSERT(get_size(&arr) == 2048);
    ASSERT(arr.cap == 2048 * sizeof(int));
    int *ptr = arr.ptr;
    for (size_t i = 0; i < 2048; ++i) {
      ASSERT(ptr[i] == i);
    }
    free_vec(&arr);
  }
  // Second test
  {
    vec_t arr = create_vec(64, sizeof(int));
    // Adding multiple uint32_t values;
    for (uint32_t i = 0; i < 2048; ++i) {
      append(&arr, &i);
    }

    ASSERT(get_size(&arr) == 2048);
    ASSERT(arr.cap == 2048 * sizeof(int));
    // Now popping all values.
    for (size_t i = 0; i < 1024; ++i) {
      int value = *(int*)get_last(&arr);
      pop(&arr);
      ASSERT(value == 2048 - i - 1);
      ASSERT(get_size(&arr) == 2048 - i - 1);
    }

    ASSERT(get_size(&arr) == 1024);
    ASSERT(arr.cap == 2048 * sizeof(int));
    // Shrinks the array now.
    pop(&arr);
    ASSERT(get_size(&arr) == 1023);
    ASSERT(arr.cap == 1024 * sizeof(int));

    for (size_t i = 0; i < 511; ++i) {
      int value = *(int*)get_last(&arr);
      pop(&arr);
      ASSERT(value == 1023 - i - 1);
      ASSERT(get_size(&arr) == 1023 - i - 1);
    }
    // Free the dyn_array.
    free_vec(&arr);
  }
  // Third test: using custom type.
  {
    vec_t arr = create_vec(64, sizeof(custom_t));
    for (size_t i = 0; i < 100; ++i) {
      custom_t value = (custom_t) {
        .fvalue = i * 1.5,
        .value = i * 2
      };
      append(&arr, &value);
    }

    ASSERT(get_size(&arr) == 100);

    for (size_t i = 0; i < get_size(&arr); ++i) {
      custom_t val = *(custom_t*)get_at(&arr, i);
      ASSERT(val.fvalue == i * 1.5);
      ASSERT(val.value == i * 2);
    }

    free_vec(&arr);
  }
  return 0;
}
