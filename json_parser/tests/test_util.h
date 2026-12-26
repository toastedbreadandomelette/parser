#ifndef __CJTEST_UTIL_H__
#define __CJTEST_UTIL_H__

#include <stdio.h>
#include "../include/json.h"
#include "../include/arena.h"

#define ASSERT_EQ(a, b) \
  if (a != b) { \
    fprintf(stderr, "Expected %s == %s at line %d\n", #a, #b, __LINE__); \
    exit(1); \
  }

#define ASSERT(a) \
  if (!(a)) { \
    fprintf(stderr, "Expected %s at line %d\n", #a, __LINE__); \
    exit(1); \
  }

#endif
