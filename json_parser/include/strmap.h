#ifndef __CJSTRMAP_H__
#define __CJSTRMAP_H__

#include <stdlib.h>
#include <string.h>
#include "./arena.h"

/**
 * @brief Basic string type
 * TODO: Create string view type.
 */
typedef struct str_t {
  ptr_t str;
  size_t length;
} str_t;

/**
 * @brief Create string from char*
 * @param str string
 * @param allocator allocator (passing in bytes).
 */
static inline str_t create_new_str(arena_t *arena, const char* str) {
  // Calculated using strlen.
  const size_t length = strlen(str);
  arena_ptr_t ptr = allocate(arena, length * sizeof(char));

  // Not possible, maybe create an error type.
  if (ptr.ptr == NULL_PTR_T.ptr) {
    exit(1);
  }

  str_t string = (str_t) {
    .str = ptr,
    .length = length,
  };

  memcpy(get_ptr_from_arena_ptr_t(arena, ptr), str, length);
  return string;
}

/**
 * @brief Short or long string.
 */
typedef union str_type_t {
  size_t short_str;
  str_t long_str;
} str_type_t;

/** For smaller */
typedef struct obj_map_t {
  size_t hash;
  void *key;
  void *value;
} obj_map_t;

#endif
