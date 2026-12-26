#include "../include/json.h"
#include "./test_util.h"
#include <stdio.h>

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
  json_t json = init_json(100, 100);
  srand(time(NULL));
  {

  }
  return 0;
}
