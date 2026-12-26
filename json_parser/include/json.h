#ifndef __CJJSON_H__
#define __CJJSON_H__

#include "./arena.h"
#include "./strmap.h"

#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

/** Json Type. */
enum json_type {
  Number,
  Real,
  String,
  Bool,
  Null,
  Array,
  Object,
  Count,
};

typedef enum json_type json_type_t;

/** JSON reference in arena_t */
typedef struct jvalue_t {
  json_type_t type;
  arena_ptr_t reference;
} jvalue_t;

/** Boolean handler */
typedef struct bool_handler_t {
  arena_t boolean_arena;
  // This is bit offset and not byte offset
  size_t offset;
} bool_handler_t;

/** Uncommitted array arena. */
typedef struct jarr_uc_t {
  // Array arena, where final values are commited.
  arena_t array_arena;
  // Uncommited array workspace.
  // All of the value added here are jvalue_t
  arena_t uc_array_arena;
} jarr_uc_t;

/** Object parsing */
typedef struct jobj_uc_t {
  arena_t object_arena;
  arena_t uc_object_arena;
} jobj_uc_t;

/** Final details of data. */
typedef struct json_t {
  bool_handler_t boolean_arena;
  arena_t number_arena;
  arena_t real_arena;
  arena_t string_arena;
  jarr_uc_t array_ptr_arena;
  jobj_uc_t object_arena;
  jvalue_t* root_data;
} json_t;

// ------------- BOOLEAN HANDLER --------------- //

/** Special boolean pointer, using with set_bool_and_return for targeted use */
typedef arena_ptr_t bool_ptr_t;

/** Initialize boolean arena */
static inline bool_handler_t create_boolean_handler(size_t initial_size) {
  return (bool_handler_t) {
    .boolean_arena = create_arena(initial_size),
    .offset = 0,
  };
};

/** Sets value in a bit array and returns. */
static bool_ptr_t set_bool_and_return(bool_handler_t* bhandler, const bool value) {
  size_t block = (bhandler->offset) >> 3;
  size_t bit = (bhandler->offset) & 7;
  char *ptr = (char*)get_ptr_from_arena_ptr_t(
    &bhandler->boolean_arena, 
    BASE_PTR_T
  );
  if (block > bhandler->boolean_arena.offset) {
    // Allocate from arena, handles the resizing efficiently.
    // Reset ptr in case reallocation increases arena size, and set that value
    // to zero.
    allocate(&bhandler->boolean_arena, sizeof(byte_t));
    ptr = (char*)get_ptr_from_arena_ptr_t(
      &bhandler->boolean_arena, 
      BASE_PTR_T
    );
    ptr[block] = 0;
  }

  if (value) {
    ptr[block] |= (1 << bit);
  } else {
    ptr[block] &= ~(1 << bit);
  }
  size_t returned_value = bhandler->offset++;

  return (bool_ptr_t) {.ptr = returned_value};
}

/** Get boolean value from bool_ptr_t */
static inline bool get_bool_from_ptr(bool_handler_t *handler, bool_ptr_t value) {
  // Probably expect likely, won't go out of bounds.
  if (__builtin_expect(value.ptr <= handler->offset, 1)) {
    char *ptr = (char*)get_ptr_from_arena_ptr_t(
      &handler->boolean_arena, 
      BASE_PTR_T
    );
    return (ptr[value.ptr >> 3] & (1 << (value.ptr & 7))) > 0;
  }
  return false;
}

// ----------------- END ------------------- //

// ------- BEGIN JVALUE ARRAY PARSING ------ //

const size_t HASH_MASK = 0x7FFFFFFFFFFFFFFFULL;
const size_t OCCUPIED_MASK = HASH_MASK + 1ULL;

typedef arena_ptr_t arena_uc_ptr_t;

/** Return a starting pointer for the arena. */
static inline arena_uc_ptr_t create_array_in_uc(jarr_uc_t *arr_handler) {
  return get_offset_ptr(&arr_handler->uc_array_arena); 
}

/** Add consider the last ref is array */
static void add_to_array_uc(jarr_uc_t *arr_handler, const jvalue_t value) {
  // Any elements checked in '[' and ']' will be uncommitted.
  // These will be unwrapped, and copied to the main array arena.
  arena_ptr_t jvalue_mem = allocate(&arr_handler->uc_array_arena, sizeof(value));
  void *jvalue_mem_ptr = get_ptr_from_arena_ptr_t(&arr_handler->uc_array_arena, jvalue_mem);
  // Copy
  memcpy(jvalue_mem_ptr, &value, sizeof(value));
}

/** Commit to main after an array scanning is completed */
static arena_ptr_t commit_to_main(jarr_uc_t *arr_handler, const arena_ptr_t uc_ptr_start, const size_t bytes_to_copy){
  // Main arena
  void *starting_point = get_ptr_from_arena_ptr_t(
    &arr_handler->uc_array_arena,
    uc_ptr_start
  );
  // TODO: handle error here too
  // Get length and allocate that too.
  uint32_t value = bytes_to_copy / sizeof(jvalue_t);
  arena_ptr_t allocated = allocate(&arr_handler->array_arena, value + bytes_to_copy);
  void *dest_pointer = get_ptr_from_arena_ptr_t(&arr_handler->array_arena, allocated);
  // Write length first and then the data.
  memcpy(dest_pointer, &value, sizeof(value));
  memcpy(dest_pointer + sizeof(value), starting_point, bytes_to_copy);
  // Deallocate.
  arr_handler->uc_array_arena.offset = uc_ptr_start.ptr;
  return allocated;
}

// ------- END JVALUE ARRAY PARSING ------- //

// ------- BEGIN JVALUE OBJECT ------------ //

// Renaming str_ptr_t for naming string type pointers in arena.
typedef arena_ptr_t str_ptr_t;

/** Object key value pair in the arena. 
 * Knowing that during parse, we can add consecutively,
 * but after commit, we can perform bucket allocations on actual commit. */
typedef struct obj_kv_t {
  // Make sure that these hash values generated are
  // ANDED with `0x7FFF'FFFF'FFFF'FFFFULL`.
  // MSB will tell us an occupied map. It's modulo
  // with total buckets will tell which bucket was it allotted to.
  // On collision, algo will perform linear probing.
  size_t hash;
  str_ptr_t key;
  jvalue_t value;
} obj_kv_t;

/** Get string pointer, otherwise NULL_PTR_T on invalid value */
static inline str_ptr_t get_arena_str_pointer_from_jvalue_t(const jvalue_t str) {
  if (__builtin_expect(str.type == String, 1)) {
    return str.reference;
  }
  return NULL_PTR_T;
}

/** String pointer to str, this points to actual string in arena, but length
 * is a copy read from the buffer. */
static inline str_t str_ptr_t_to_str_t(arena_t *str_arena, str_ptr_t ptr) {
  uint32_t len;
  void* chrptr = get_ptr_from_arena_ptr_t(str_arena, ptr);
  memcpy(&len, chrptr, sizeof(len));
  return (str_t) {
    .str = (ptr_t){.ptr = ptr.ptr + sizeof(len)},
    .length = len
  };
}

/** Copy string pointers and values. */
static void add_to_object_uc(jobj_uc_t *obj_handler, arena_t *str_arena, const jvalue_t key, const jvalue_t value) {
  arena_ptr_t jvalue_mem = allocate(&obj_handler->uc_object_arena, sizeof(obj_kv_t));
  arena_ptr_t str_pointer = get_arena_str_pointer_from_jvalue_t(key);

  if (str_pointer.ptr == NULL_PTR_T.ptr) {
    // TODO: handle error here.
    return;
  }

  void *jvalue_mem_ptr = get_ptr_from_arena_ptr_t(&obj_handler->uc_object_arena, jvalue_mem);
  obj_kv_t key_value_pair = (obj_kv_t) {
    .hash = 0,
    .key = str_pointer,
    .value = value,
  };

  memcpy(jvalue_mem_ptr, &key_value_pair, sizeof(key_value_pair));
}

/** Generate a hash. A slight variation of FNV-1a. */
static size_t generate_hash(arena_t *arena, const str_ptr_t string_ptr) {
  size_t hash = 14695981039346656037ULL;
  const size_t prime = 1099511628211ULL;
  str_t string = str_ptr_t_to_str_t(arena, string_ptr);
  char *str = (char*)get_ptr_from_arena_ptr_t(arena, string.str) + sizeof(uint32_t);

  for (size_t index = 0; index <= string.length; index += 8) {
    size_t content;
    // This can create different hash depending on system's 
    // endianness, but it's okay.
    size_t copy_length = sizeof(content) > (string.length - index) 
      ? (string.length - index) 
      : sizeof(content);
    memcpy(&content, str + index, copy_length);
    hash ^= content;
    hash *= prime;
  }
  // XOR to leave the MSB.
  return hash & HASH_MASK;
}

static size_t generate_hash_str(const char* str) {
  size_t hash = 14695981039346656037ULL;
  const size_t prime = 1099511628211ULL;
  const size_t len = strlen(str);

  for (size_t index = 0; index <= len; index += sizeof(size_t)) {
    size_t content;
    // This can create different hash depending on system's 
    // endianness, but it's okay.
    size_t copy_length = sizeof(content) > (len - index) 
      ? (len - index) 
      : sizeof(content);
    memcpy(&content, str + index, copy_length);
    hash ^= content;
    hash *= prime;
  }
  // XOR to leave the MSB.
  return hash & HASH_MASK;
}

/** Assign to bucket */
static void assign_to_bucket(obj_kv_t *dst, obj_kv_t *src, const size_t total_buckets) {
  size_t bucket = src->hash % total_buckets;
  size_t total_jumps = 0;

  while ((dst[bucket].hash & OCCUPIED_MASK) && total_jumps < total_buckets) {
    bucket = (bucket + 1) % total_buckets;
    ++total_jumps;
  }

  // Total jumps are guaranteed to be less than total buckets though.
  dst[bucket] = *src;
  dst[bucket].hash |= OCCUPIED_MASK;
}

/** Since these are pointers, we copy from source, allocate to a bucket and move ahead.
 * The src data will point to start of the container.
 */
static void create_hashmap_onto_arena(void *src, void *dst, arena_t *str_arena, size_t bytes_to_copy) {
  memset(dst, 0, bytes_to_copy);
  const size_t total_elements = bytes_to_copy / sizeof(obj_kv_t);

  // Copy from uncommited arena to committed one.
  for (size_t index = 0; index < total_elements; ++index) {
    obj_kv_t *first_value = (obj_kv_t*)src + index;
    size_t hash = generate_hash(str_arena, first_value->key);
    first_value->hash = hash;
    assign_to_bucket((obj_kv_t*)dst, first_value, total_elements);
  }
}

struct json_t;
typedef struct json_t json_t;

/** Commit object from scratch arena to main arena. */
static void commit_obj_to_main(json_t *json, const arena_ptr_t starting_point, const size_t bytes_to_copy) {
  // Create a scratch arena with bucket.
  // Knowing that bytes_to_copy will be multiple of sizeof(obj_kv_t)
  jobj_uc_t *obj_handler = &json->object_arena;
  // We should also add a length somewhere, innit?
  // Also, write total amount of buckets we're assigning.
  uint32_t total_buckets = bytes_to_copy / sizeof(obj_kv_t);
  arena_ptr_t mem = allocate(&obj_handler->object_arena, total_buckets + bytes_to_copy);
  // Final bucket, but assign based on their hashes
  void *final_bucket = get_ptr_from_arena_ptr_t(&obj_handler->object_arena, mem);
  // First write the length and then commit all the values.
  memcpy(final_bucket, &total_buckets, sizeof(total_buckets));
  // Uncommited values.
  void *uc_bucket = get_ptr_from_arena_ptr_t(&obj_handler->uc_object_arena, starting_point);
  create_hashmap_onto_arena(final_bucket + sizeof(total_buckets), uc_bucket, &json->string_arena, bytes_to_copy);
  // After all the buckets are assigned, we free the uncommitted arena.
  // Probably create a free function for arena?
  obj_handler->uc_object_arena.offset = starting_point.ptr;
}

// ------- END JVALUE OBJECT -------------- //

/** Add floating value, and returns the reference. */
static inline jvalue_t add_floating(json_t *json, const double value) {
  arena_t *real_arena = &json->real_arena;
  arena_ptr_t resultant = allocate(real_arena, sizeof(double));
  *(double*)(get_ptr_from_arena_ptr_t(real_arena, resultant)) = value;

  return (jvalue_t) {
    .type = Real,
    .reference = resultant,
  };
}

/** Adds integer value, and returns arena reference. */
static inline jvalue_t add_number(json_t *json, const int64_t value) {
  arena_t *number_arena = &json->number_arena;
  arena_ptr_t resultant = allocate(number_arena, sizeof(int64_t));
  // This will be aligned well.
  *(int64_t*)(get_ptr_from_arena_ptr_t(number_arena, resultant)) = value;

  return (jvalue_t) {
    .type = Number,
    .reference = resultant,
  };
}

/** Returns null, note that it doesn't need any reference. */
static inline jvalue_t create_null() {
  return (jvalue_t) {
    .type = Null,
    .reference = NULL_PTR_T,
  };
}

/** Link boolean, this would be a bitarray, so returns logical bit reference */
static inline jvalue_t add_boolean(json_t *json, const bool parsed) {
  bool_ptr_t value = set_bool_and_return(&json->boolean_arena, parsed); 
  return (jvalue_t) {
    .type = Bool,
    .reference = value,
  };
}

// -------------------- STRING RELATED WRITES ------------------------------ //

/** Writing this pointer for writing to arena. */
typedef struct {
  // Starting point: This reads from the length
  str_ptr_t starting_point;
  // Current pointer to write to.
  str_ptr_t curr_pointer;
} str_writer_t;

/** Commit the value and return jvalue_t */
static inline jvalue_t commit_string(json_t *json, str_writer_t *writer) {
  uint32_t length = writer->curr_pointer.ptr - writer->starting_point.ptr - sizeof(uint32_t);
  void *str_length = get_ptr_from_arena_ptr_t(&json->string_arena, writer->starting_point);
  // TODO: We can either align this for 4 or make this configurable
  memcpy(str_length, &length, sizeof(length));
  return (jvalue_t) {
    .type = String,
    .reference = writer->starting_point,
  };
}

/** Write additional string parsed. */
static void write_string_to_writer(json_t *json, str_writer_t *writer, const char *value, size_t bytes_to_copy) {
  arena_t *string_arena = &json->string_arena;
  // We know that string allocation would be contiguous while parsing.
  arena_ptr_t point_to_write_to = allocate(string_arena, bytes_to_copy);
  void *ptr = get_ptr_from_arena_ptr_t(string_arena, point_to_write_to);
  memcpy(ptr, value, bytes_to_copy);
  writer->curr_pointer.ptr += bytes_to_copy;
}

/** Create a string writer. */
static str_writer_t create_string_writer(json_t *json, const char *value, size_t bytes_to_copy) {
  arena_t *string_arena = &json->string_arena;
  arena_ptr_t starting_point = allocate(string_arena, bytes_to_copy + sizeof(uint32_t));
  void* ptr = get_ptr_from_arena_ptr_t(string_arena, starting_point);
  // First 4 bytes will be reserved for copying the length.
  memcpy(ptr + sizeof(uint32_t), value, bytes_to_copy);
  return (str_writer_t) {
    .starting_point = starting_point,
    .curr_pointer = (str_ptr_t) {.ptr = starting_point.ptr + sizeof(uint32_t) + bytes_to_copy},
  };
}

/** Add string, first length and all the contents, knowing that there were
 * no issues with backslashes. */ 
static jvalue_t write_string_to_arena(json_t *json, const char* value, size_t length) {
  arena_t *string_arena = &json->string_arena;

  // We should write the length as well as string.
  size_t overall_size = sizeof(uint32_t) + (sizeof(char) * length);
  uint32_t len = length;

  arena_ptr_t resultant = allocate(string_arena, overall_size);
  void* ptr = get_ptr_from_arena_ptr_t(string_arena, resultant);

  // Write first, the length and then the value.
  memcpy(ptr, &len, sizeof(len));
  memcpy(ptr + sizeof(len), (void*)value, length * sizeof(char));

  return (jvalue_t) {
    .type = String,
    .reference = resultant
  };
}

// --------------------- STRING RELATED WRITES END ---------------------------//

/** Add to array, and based on the type, we'll have the reference.*/
static inline void add_to_array(json_t *json, const jvalue_t value) {
  // Adds to UC.
  jarr_uc_t *arr_handler = &json->array_ptr_arena;
  add_to_array_uc(arr_handler, value);
}

// Add to object involves a strict string and a json value 
static inline void add_to_object(json_t *json, const jvalue_t key, const jvalue_t value) {
  // Adds to UC.
  jobj_uc_t *obj_handler = &json->object_arena;
  add_to_object_uc(obj_handler, &json->string_arena, key, value);
}

/** JSON initialization. */
static inline json_t init_json(const size_t per_arena_byte_size, const size_t scratch_byte_size) {
  json_t json = (json_t) {
    .array_ptr_arena = (jarr_uc_t) {
      .array_arena = create_arena(per_arena_byte_size),
      .uc_array_arena = create_arena(scratch_byte_size),
    },
    .boolean_arena = create_arena(per_arena_byte_size),
    .number_arena = create_arena(per_arena_byte_size),
    .string_arena = create_arena(per_arena_byte_size),
    .real_arena = create_arena(per_arena_byte_size),
    .root_data = NULL,
    .object_arena = (jobj_uc_t) {
      .object_arena = create_arena(per_arena_byte_size),
      .uc_object_arena = create_arena(scratch_byte_size),
    }
  };
  // Initialize to zero brother
  return json;
}

/** Get json value from array (probably). Returns Count on invalid jvalue_t. */
static jvalue_t get_from_array(json_t *json, jvalue_t jvalue, size_t index) {
  if (__builtin_expect(jvalue.type != Array, 0)) {
    return (jvalue_t) {
      .reference = NULL_PTR_T,
      .type = Count,
    };
  }
  void *arr_ptr = get_ptr_from_arena_ptr_t(&json->array_ptr_arena.array_arena, jvalue.reference);
  uint32_t length = *(uint32_t*)arr_ptr;
  if (__builtin_expect(index >= length, 0)) {
    return (jvalue_t) {
      .reference = NULL_PTR_T,
      .type = Count,
    }; 
  }
  return *((jvalue_t*)(arr_ptr + 4) + index); 
}

/** Get from object */
static jvalue_t get_from_object(json_t *json, jvalue_t jvalue, const char* string) {
  if (__builtin_expect(jvalue.type != Object, 0)) {
    return (jvalue_t) {
      .reference = NULL_PTR_T,
      .type = Count,
    };
  }
  void *arr_ptr = get_ptr_from_arena_ptr_t(&json->object_arena.object_arena, jvalue.reference);
  // Bucket size
  uint32_t length = *(uint32_t*)arr_ptr;
  size_t hash = generate_hash_str(string);

  void *bucket_ptr = arr_ptr + sizeof(uint32_t);
  size_t bucket_id = hash % length;
  size_t jumps = 0;
  while (jumps < length) {
    obj_kv_t value = *(obj_kv_t*)(bucket_ptr + bucket_id * sizeof(obj_kv_t));
    if (value.hash & HASH_MASK != hash) {
      break;
    }
    bucket_id = (bucket_id + 1) % length;
    ++jumps;
  }
  if (jumps == length) {
    return (jvalue_t) {
      .reference = NULL_PTR_T,
      .type = Count,
    };
  }
  // Return value.
  obj_kv_t value = *(obj_kv_t*)(bucket_ptr + bucket_id * sizeof(obj_kv_t));
  return value.value;
}

/** Get values from jvalue_t. 
 * Note that for strings, char *c should be passed as &c.
 * The value will be allocated and returned. Note that user has to
 * free the memory.
 * TODO: Distinction between NULL values and ARRAY/OBJECT returns. */
static void* get_primitive_value(json_t* json, jvalue_t jvalue, void* mem_alloted) {
  switch (jvalue.type) {
    case Null: {
      mem_alloted = NULL;
      break;
    }
    case Number: {
      void *value = get_ptr_from_arena_ptr_t(&json->number_arena, jvalue.reference);
      *(int64_t*)mem_alloted = *(int64_t*)value;
      break;
    }
    case String: {
      str_t value = str_ptr_t_to_str_t(&json->string_arena, jvalue.reference);
      void *str_ptr = get_ptr_from_arena_ptr_t(&json->string_arena, value.str);
      // Mem alloted will be char**
      char **mem = (char**)mem_alloted;
      *mem = malloc(value.length + 1);
      memcpy(*mem, str_ptr, value.length);
      *((*mem) + value.length) = '\0';
      break;
    }
    case Bool: {
      const bool value = get_bool_from_ptr(&json->boolean_arena, jvalue.reference);
      *(bool*)mem_alloted = value;
      break;
    }
    case Real: {
      const void* value = get_ptr_from_arena_ptr_t(&json->real_arena, jvalue.reference);
      *(double*)mem_alloted = *(double*)value;
      break;
    }
    default:
      mem_alloted = NULL;
      break;
  }
}

/** Frees all the arena values. */
static inline void free_json(json_t *json) {
  free_arena(&json->array_ptr_arena.array_arena);
  free_arena(&json->array_ptr_arena.uc_array_arena);

  free_arena(&json->boolean_arena.boolean_arena);
  free_arena(&json->number_arena);
  free_arena(&json->string_arena);
  free_arena(&json->real_arena);

  free_arena(&json->object_arena.object_arena);
  free_arena(&json->object_arena.uc_object_arena);
}

#endif // !__CJJSON_H__

