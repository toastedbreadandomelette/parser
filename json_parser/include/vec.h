#ifndef __CJVEC_H__
#define __CJVEC_H__

#include <stdlib.h>
#include <string.h>

/** Vector: Can be used as a stack. */
typedef struct vec_t {
  void *ptr;
  size_t n;
  size_t element_size;
  size_t cap;
} vec_t;

static inline vec_t create_vec(size_t reserved_space_bytes, size_t element_size) {
  // element_size should divide reserved_space_bytes.
  void *ptr = malloc(reserved_space_bytes);
  if (ptr == NULL) {
    // TODO: return an error probably here
    exit(1);
  }

  return (vec_t) {
    .ptr = ptr,
    .n = 0,
    .element_size = element_size,
    .cap = reserved_space_bytes
  };
}

static void resize_array(vec_t *array, size_t new_byte_size) {
  void *new_ptr = realloc(array->ptr, new_byte_size);
  // TODO: handle the error.
  if (!new_ptr) {
    exit(1);
  }
  array->ptr = new_ptr;
  array->cap = new_byte_size;
}

/** Append elements in an array */
static void append(vec_t *array, void *value) {
  // If exceeds the length, increase memory.
  size_t final_cap = array->cap;
  
  while (array->n + array->element_size > final_cap) {
    final_cap <<= 1;
  }

  if (final_cap != array->cap) {
    resize_array(array, final_cap);
  }

  void *dest = array->ptr + array->n;
  memcpy(dest, value, array->element_size);
  array->n += array->element_size;
}

/** Get array size */
static inline size_t get_size(vec_t *array) {
  return array->n / array->element_size;
}

/** Pop the last element, but does not return. To do so, use get_last. */
static void pop(vec_t *array) {
  if (__builtin_expect(array->n == 0, 0)) return;
  array->n -= array->element_size;

  // Resize to half of the actual value.
  if (array->n < (array->cap >> 1)) {
    resize_array(array, array->cap >> 1);
  }
}

/** Gets the last element, returns null on empty */
static inline void* get_last(vec_t *array) {
  // Expecting this check will not happen that frequently.
  if (__builtin_expect(array->n == 0, 0)) {
    return NULL;
  }
  return array->ptr + array->n - array->element_size;
}

/** Gets the pointer pointing to nth element, returns null on invalid index */
static inline void* get_at(vec_t *array, size_t index) {
  // Expecting this check will not happen that frequently.
  if (__builtin_expect(get_size(array) <= index, 0)) {
    return NULL;
  }
  return array->ptr + index * array->element_size;
}

static inline void free_vec(vec_t *arr) {
  free(arr->ptr);
  arr->ptr = NULL;
  arr->n = 0;
}

#endif // __CJDYN_ARRAY_H__
