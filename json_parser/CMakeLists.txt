cmake_minimum_required(VERSION 3.13)

project(nd_array)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "-O3 -mavx -mfma -march=native")

file(GLOB SOURCES "main.c")

enable_testing()

add_executable(parser ${SOURCES})

add_executable(arena_test tests/test_arena.c)
target_include_directories(arena_test PRIVATE include)
add_test(NAME arena_test COMMAND arena_test)

add_executable(vec_test tests/test_vec.c)
target_include_directories(vec_test PRIVATE include)
add_test(NAME vec_test COMMAND vec_test)

add_executable(json_test tests/test_json.c)
target_include_directories(json_test PRIVATE include)
add_test(NAME json_test COMMAND json_test)


add_executable(json_test2 tests/test_json2.c)
target_include_directories(json_test2 PRIVATE include)
add_test(NAME json_test2 COMMAND json_test2)