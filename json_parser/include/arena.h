#ifndef __CJARENA_H__
#define __CJARENA_H__

#include <stdlib.h>
#include <string.h>

/**
 * @brief Pointer details.
 */
typedef struct ptr_t {
  size_t ptr;
} ptr_t;

typedef char byte_t;

/** NULL POINTER for ptr_t or arena_ptr_t */
const ptr_t NULL_PTR_T = (ptr_t) {.ptr = 0xFFFFFFFFFFFFFFFF}; 
/** BASE POINTER for ptr_t or arena_ptr_t */
const ptr_t BASE_PTR_T = (ptr_t) {.ptr = 0}; 

/**
 * @brief Arena pointer details.
 */
typedef ptr_t arena_ptr_t;

/**
 * @brief A Bump arena alloc. Note that this is not thread-safe.
 */
typedef struct arena_t {
  void *ptr;
  size_t offset;
  size_t capacity;
} arena_t;

/** Creates arena of `byte_size`. */
static inline arena_t create_arena(size_t byte_size) {
  // Right now, we'll create this with malloc.
  void *ptr = malloc(byte_size);
  if (ptr == NULL) {
    exit(1);
  }
  return (arena_t){
    .ptr = ptr,
    .offset = 0,
    .capacity = byte_size
  };
}

static inline void *get_ptr_from_arena_ptr_t(arena_t *arena, arena_ptr_t ptr){
  return arena->ptr + ptr.ptr;
}

void resize_arena(arena_t *arena, size_t byte_size) {
  // Right now, we'll create this with malloc;
  arena->ptr = realloc(arena->ptr, byte_size);
  // TODO: Handle this error properly.
  if (__builtin_expect(arena->ptr == NULL, 0)) {
    exit(1);
  }
  arena->capacity = byte_size;
}

/** Get arena offset. */
static inline arena_ptr_t get_offset_ptr(arena_t *arena) {
  return (arena_ptr_t) {.ptr = arena->offset};
}

/**
 * Size returned will be `requested_size`. Also note that the size to be cleared
 * is also handled by the caller.
 */
static arena_ptr_t allocate(arena_t *arena, size_t requested_size) {
  size_t final_capacity = arena->capacity;

  while (final_capacity < requested_size + arena->offset) {
    final_capacity <<= 1;
  }
  // No evicted areas found, search for newer area.
  if (final_capacity != arena->capacity) {
    // Resize the arena, but currently, fragmented areas will be ignored.
    resize_arena(arena, final_capacity);
  }

  size_t ptr = arena->offset;
  arena->offset += requested_size;
  return (arena_ptr_t) {.ptr = ptr};
}

void free_arena(arena_t *arena) {
  free(arena->ptr);
}

#endif
