#ifndef __CJ_PARSER_H__
#define __CJ_PARSER_H__

#include <stdlib.h>
#include <stdbool.h>

#include "./arena.h"
#include "./reader.h"
#include "./json.h"
#include "./vec.h"

#if defined (__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
  #define IS_LITTLE_ENDIAN 1
  #define IS_BIG_ENDIAN 0
#elif defined (__BYTE_ORDER__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
  #define IS_LITTLE_ENDIAN 0
  #define IS_BIG_ENDIAN 1
#endif

/** EXP TABLE NEGATIVE */
const double EXP10_NEGTABLE[32] = {
  1e-0, 1e-1, 1e-2, 1e-3, 1e-4, 1e-5, 1e-6, 1e-7, 
  1e-8, 1e-9, 1e-10, 1e-11, 1e-12, 1e-13, 1e-14, 1e-15,
  1e-16, 1e-17, 1e-18, 1e-19, 1e-20, 1e-21, 1e-22, 1e-23,
  1e-24, 1e-25, 2e-26, 1e-27, 1e-28, 1e-29, 1e-30, 1e-31,
};

/** EXP TABLE POSITIVE */
const double EXP10_POSTABLE[32] = {
  1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 
  1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15,
  1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22, 1e23,
  1e24, 1e25, 2e26, 1e27, 1e28, 1e29, 1e30, 1e31,
};

// TODO: Proper error result.
static jvalue_t parse_number(json_t *json, reader_t *reader) {
  char chr = read_curr_char(reader);

  bool sign = chr == '+' || chr == '-';
  bool is_negative = chr == '-';

  reader->pointer += sign;
  int64_t num = 0;
  size_t fraction = 0;
  size_t frac_log = 0;
  int64_t exponent = 0;

  // Read till invalid.
  chr = read_next_char(reader);
  while ('0' <= chr && chr <= '9') {
    num *= 10;
    num += chr - '0';
    chr = read_next_char(reader);
  }

  // Fraction encountered.
  if (chr == '.') {
    chr = read_next_char(reader);    
    
    while ('0' <= chr && chr <= '9') {
      ++frac_log;
      fraction *= 10;
      fraction += chr - '0';
      chr = read_next_char(reader);
    }
  } else if (chr != 'e' && chr != 'E') {
    return create_null();
  }

  // Exponent encountered.
  bool is_exponent_negative = false;
  if (chr == 'e' || chr == 'E') {
    chr = read_next_char(reader);
    bool is_exponent_sign = chr == '+' || chr == '-';
    is_exponent_negative = chr == '-';

    if (is_exponent_sign) {
      chr = read_next_char(reader);
    }

    while ('0' <= chr && chr <= '9') {
      exponent *= 10;
      exponent += chr - '0';
      chr = read_next_char(reader);
    }
    exponent = chr == '-' ? -exponent : exponent;
  }
  
  // Convert to appropriate number.
  if (fraction == 0 && exponent == 0) {
    num = is_negative ? -num : num;
    return add_number(json, num);
  } else if (exponent == 0) {
    double value = (double)num + ((double)fraction * EXP10_NEGTABLE[frac_log]); 
    value = is_negative ? -value : value;
    return add_floating(json, value);
  } else {
    double value = (double)num + ((double)fraction * EXP10_NEGTABLE[frac_log]);
    
    if (exponent < 0) {
      exponent = -exponent;
      while (exponent >= 32) {
        value *= 1e-32;
        exponent -= 32;
      }
      value *= EXP10_NEGTABLE[exponent];
    } else {
      while (exponent >= 32) {
        value *= 1e-32;
        exponent -= 32;
      }
      value *= EXP10_NEGTABLE[exponent];
    }
    value = is_negative ? -value : value;
    return add_floating(json, value);
  }
}

// ------- STRING UTILS ------------ // 

const size_t ONE = 0x0101010101010101ULL;
const size_t MASK = 0x8080808080808080ULL;
const size_t NON_NEG = ONE * 0x7FULL;

/** Check if any one is equal.*/
static inline bool equals(const size_t value, const uint8_t chr) {
  size_t char_qword = ONE * (size_t)chr;
  size_t nl_mask = value ^ char_qword;
  size_t check = nl_mask | ((nl_mask & NON_NEG) + NON_NEG);
  return (~check & MASK) != 0;
}

/** Read the string till it finds the ".*/
static void read_string(reader_t *reader) {
  // Skip one char and note down the pointer.
  reader->pointer++;
  size_t starting_offset = reader->pointer;

  while (true) {
    size_t value = read_next_qword(reader); 
    // Exit if terminated.
    if (equals(value, '"')) {
      // Copy the overall string into the 

    }
    if (equals(value, '\\')) {
      // Needs
    }
  }
}

// -------- BOOLEAN UTILS ---------- //

/** Checks whether value is true "[74, 72, 75, 65]" */
static inline bool equals_true(const uint32_t value) {
#if IS_LITTLE_ENDIAN
  return value == 0x65757274;
#elif IS_BIG_ENDIAN
  return value == 0x74727565;
#else
  return value == 0x74727565;
#endif
}

/** Checks whether value is null "[6E, 75, 6C, 6C]" */
static inline bool equals_null(const uint32_t value) {
#if IS_LITTLE_ENDIAN
  return value == 0x6C6C756E;
#elif IS_BIG_ENDIAN
  return value == 0x6E756C6C;
#else
  return value == 0x6E756C6C;
#endif
}

/** Checks whether value is false "[66, 61, 6C, 71, 65]" */
static inline bool equals_false(const uint64_t value) {
#if IS_LITTLE_ENDIAN
  return (value & 0xFFFFFFFFFF) == 0x65716C6166;
#elif IS_BIG_ENDIAN
  return (value & 0xFFFFFFFFFF000000) == 0x66616C7165000000;
#else
  return (value & 0xFFFFFFFFFF) == 0x65716C6166;
#endif
}

/** Anything that is being processed is tracked here. */
typedef struct {
  // Uncommitted ptr (For each of their arena, this is optimized though).
  arena_uc_ptr_t uc_ptr;
  // Value type, this would be either an array or a map
  // (probably won't need this).
  json_type_t type;
} uc_tracker_t;

// Main JSON reading loop.
static void parse_json(json_t *json, const char *file_path) {
  reader_t reader = create_reader_for_file(file_path);
  vec_t container_stack = create_vec(1024, sizeof(uc_tracker_t));

  while (true) {
    // TODO: skip whitespaces. 
    char chr = read_curr_char(&reader);

    switch (chr) {
      // Probably a number.
      case '0' ... '9':
      case '-':
      case '+': {
        jvalue_t number = parse_number(json, &reader);
        // Adding to container.
        break;
      }

      // Case true.
      case 't': {
        // Read 4 bytes at once and compare
        uint32_t value = read_curr_dword(&reader);
        if (!equals_true(value)) {
          // Throw error with reading falsified 'true'
        }
        jvalue_t true_bool = add_boolean(json, true);
        // References should be stored somewhere.
        break;
      }

      case 'f': {
        uint64_t value = read_curr_qword(&reader);
        if (!equals_false(value)) {
          // Throw error with reading falsified 'true'
        }
        jvalue_t false_bool = add_boolean(json, false);
        break;
      }

      // Case null
      case 'n': {
        // Read 4 bytes at once and compare
        uint32_t value = read_curr_dword(&reader);
        if (!equals_null(value)) {
          // Throw error with reading falsified 'null'
        }
        jvalue_t null = create_null();
        break;
      }

      // Reading array.
      case '[': {
        // Creating a value
        arena_uc_ptr_t array_starting_offset = create_array_in_uc(&json->array_ptr_arena);
        uc_tracker_t array_tracker = (uc_tracker_t) {
          .uc_ptr = array_starting_offset,
          .type = Array
        };
        append(&container_stack, &array_tracker);
        break;
      }

      // Should this be at the end?
      case ']': {
        arena_uc_ptr_t origin_ptr = *(arena_uc_ptr_t*)get_last(&container_stack);
        // Commit whatever is in the latest
        arena_uc_ptr_t current_ptr = get_offset_ptr(&json->array_ptr_arena.uc_array_arena);
        // Copy to the main arena
        arena_ptr_t actual = commit_to_main(&json->array_ptr_arena, origin_ptr, current_ptr.ptr - origin_ptr.ptr);
        // This is to another uncommited value.
        if (get_size(&container_stack) == 0) {
          // This is considered final value.
        } else {

        }
      }

      // Reading object
      case '{': {
        break;
      }
      
      // Reading string.
      case '"': {
        break;
      }
    }
    // At the end, we look for terminating character.
    // It's either ',', ']' or '}'.

  }
}

#endif
