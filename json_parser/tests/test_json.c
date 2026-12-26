#include "../include/json.h"
#include "../include/vec.h"
#include "./test_util.h"
#include <stdint.h>
#include <stdio.h>
#include <time.h>

jvalue_t create_random_flat_json_value(json_t *json) {
  json_type_t type = rand() % Array;
  switch (type) {
    case Null:
      return create_null();
    case Real:
      return add_floating(json, rand() * 1.5);
    case Number:
      return add_number(json, rand());
    case Bool:
      return add_boolean(json, rand() & 1);
    case String:
      char c[11];
      int len = rand() % 10;
      len = len == 0 ? 1 : len;
      for (size_t i = 0; i < len; ++i) {
        c[i] = (rand() % 26) + 'a';
      }
      c[len] = '\0';
      return write_string_to_arena(json, c, len);
  }
}

int main () {
  srand(time(NULL));
  // First test.
  json_t json = init_json(100, 100);
  {
    vec_t arr = create_vec(1024, sizeof(bool));
    // Trying to add boolean value
    for (size_t i = 0; i < 1000; ++i) {
      bool value = (rand() % 2) ? true : false;
      append(&arr, &value);
      add_boolean(&json, value);
    }
    ASSERT(json.boolean_arena.offset == 1000);
    ASSERT(json.boolean_arena.boolean_arena.offset == (1000 - 1) >> 3);

    add_boolean(&json, rand() % 2 ? true : false);
    ASSERT(json.boolean_arena.offset == 1001);
    ASSERT(json.boolean_arena.boolean_arena.offset == 1000 >> 3);

    for (size_t i = 0; i < 1000; ++i) {
      bool value = get_bool_from_ptr(&json.boolean_arena, (bool_ptr_t){.ptr = i});
      bool stored_value = *(bool*)get_at(&arr, i);
      ASSERT(stored_value == value);
    }
    free_vec(&arr);
  }
  // Test creating strings.
  {
    size_t n = 16384;
    vec_t str_array = create_vec(64, sizeof(str_t));

    char curr[20], expected[20];
    for (size_t i = 0; i < n; ++i) {
      int length = sprintf(curr, "created_%lu", i);
      jvalue_t value = write_string_to_arena(&json, curr, length);
      str_ptr_t str_ptr = get_arena_str_pointer_from_jvalue_t(value);
      append(&str_array, &str_ptr);
    }

    for (size_t i = 0; i < n; ++i) {
      str_ptr_t str = *(str_ptr_t*)get_at(&str_array, i);
      str_t value = str_ptr_t_to_str_t(&json.string_arena, str);
      sprintf(curr, "%.*s", (int)value.length, (char*)get_ptr_from_arena_ptr_t(&json.string_arena, value.str));
      sprintf(expected, "created_%lu", i);
      ASSERT(strcmp(curr, expected) == 0);
    }

    free_vec(&str_array);
  }
  // Testing array.
  free_json(&json);
  json = init_json(1024, 1024);
  {
    size_t n = 16384;
    vec_t jvalue_array = create_vec(1024, sizeof(jvalue_t));

    // We'll create array for each of these types for, but there will be a 
    // better way to test this, and if there is, I won't be spending time there.
    vec_t num_arr = create_vec(64, sizeof(int64_t));
    vec_t real_arr = create_vec(64, sizeof(double));
    vec_t string_arr = create_vec(64, sizeof(char**));
    vec_t bool_arr = create_vec(64, sizeof(bool));
    size_t null_encountered = 0;

    for (size_t i = 0; i < n; ++i) {
      jvalue_t value = create_random_flat_json_value(&json);
      append(&jvalue_array, &value);
      switch (value.type) {
        case Number: {
          int64_t num;
          get_primitive_value(&json, value, &num);
          append(&num_arr, &num);
          break;
        }
        case Real: {
          double num;
          get_primitive_value(&json, value, &num);
          append(&real_arr, &num);
          break;
        }
        case Null: {
          ++null_encountered;
          break;
        }
        case String: {
          char *c;
          get_primitive_value(&json, value, &c);
          append(&string_arr, &c);
          break;
        }
        case Bool: {
          bool bo;
          get_primitive_value(&json, value, &bo);
          append(&bool_arr, &bo);
          break;
        }
      }
    }

    size_t num_ptr = 0;
    size_t real_ptr = 0;
    size_t bool_ptr = 0;
    size_t str_ptr = 0;
    size_t nulls = 0;
    size_t n_again = get_size(&jvalue_array);

    for (size_t i = 0; i < n_again; ++i) {
      jvalue_t value = *(jvalue_t*)get_at(&jvalue_array, i);
      switch (value.type) {
        case Number: {
          int64_t num, exp;
          get_primitive_value(&json, value, &num);
          exp = *(int64_t*)get_at(&num_arr, num_ptr++);
          ASSERT(exp == num);
          break;
        }
        case Real: {
          double num, exp;
          get_primitive_value(&json, value, &num);
          exp = *(double*)get_at(&real_arr, real_ptr++);
          ASSERT(exp == num);
          break;
        }
        case Null: {
          ++nulls;
          break;
        }
        case String: {
          char *c, *exp;
          get_primitive_value(&json, value, &c);
          exp = *(char**)get_at(&string_arr, str_ptr++);
          ASSERT(strcmp(c, exp) == 0);
          break;
        }
        case Bool: {
          bool bo, exp;
          get_primitive_value(&json, value, &bo);
          exp = *(bool*)get_at(&bool_arr, bool_ptr++);
          ASSERT(exp == bo);
          break;
        }
      }
    }
    ASSERT(nulls == null_encountered);

    free_vec(&real_arr);
    free_vec(&num_arr);
    free_vec(&bool_arr);
    for (size_t i = 0; i < str_ptr; ++i) {
      char *string = *(char**)get_at(&string_arr, i);
      free(string);
    }
    free_vec(&string_arr);
  }
  // Free Jason bruv.
  free_json(&json);
  return 0;
}
