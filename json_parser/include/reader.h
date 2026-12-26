#pragma once
#ifndef _FILE_HEADER_HPP_
#define _FILE_HEADER_HPP_
#ifdef _WIN32
#include <Windows.h>
#endif

#ifdef __linux__
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdio.h>
#endif
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

struct reader_t {
  char *buffer;
  size_t size;
  size_t pointer;
  FILE *iptr;
#ifdef _WIN32
  HANDLE file;
  void *handle;
#endif

#ifdef __linux__
  int32_t file_descriptor;
#endif
};

typedef struct reader_t reader_t;


/**
 * @brief Get size of the file
 * @param filename File to check
 * @returns size of the file (long long unsigned)
 */
static size_t get_file_size(const char *filename) {
  FILE *p_file = fopen(filename, "rb");
  fseek(p_file, 0, SEEK_END);
  size_t size = ftell(p_file);
  fclose(p_file);
  return size;
}

/**
 * @brief Loads the file using memory mapping
 * @param filepath path to the file to be opened
 * @returns void
 */
static void load_file(reader_t *reader, const char *filepath) {
  reader->size = get_file_size(filepath);

#ifdef _WIN64
  // Open file for this program
  // FILE_SHARE_READ: to have only shared read access and not write.
  // OPEN_EXISTING: only open when it exists, returns error if file does
  // not exists FILE_ATTRIBUTE_READONLY: read only flag
  // FILE_SEQUENCIAL_SCAN: optimize for sequential scanning
  reader->file = CreateFile(filepath, GENERIC_READ, FILE_SHARE_READ, NULL,
                    OPEN_EXISTING, FILE_ATTRIBUTE_READONLY, NULL);
  OVERLAPPED ol = {0};
  reader->handle = CreateFileMapping(reader->file, NULL, PAGE_READONLY, 0, 0, "");
  reader->buffer = (char *)MapViewOfFile(reader->handle, FILE_MAP_READ, 0, 0, 0);
#endif

#ifdef __linux__
  reader->file_descriptor = open(filepath, O_RDONLY);
  reader->buffer = (char *)mmap(0, reader->size, PROT_READ, MAP_SHARED, reader->file_descriptor, 0);
  if (reader->buffer == MAP_FAILED) {
    perror("Map Failed");
  }
#endif
}

/** Reader for file. Mmapped file. */
static reader_t create_reader_for_file(const char *file_path) {
  reader_t reader = (reader_t) {
    .buffer = NULL,
    .size = 0,
    .pointer = 0,
    .file_descriptor = 0,
    .iptr = NULL,
  };

  load_file(&reader, file_path);
  return reader;
}

/**
 * @brief read next character from given buffer
 */
static inline char read_curr_char(reader_t *reader) {
  return (reader->pointer >= reader->size ? EOF : reader->buffer[reader->pointer]);
}

/**
 * @brief read next character from given buffer
 */
static inline char read_next_char(reader_t *reader) {
  return (reader->pointer >= reader->size ? EOF : reader->buffer[reader->pointer++]);
}

/**
 * @brief read next character from given buffer
 */
inline size_t read_next_qword(reader_t *reader) {
  if (reader->pointer + 8 > reader->size) {
    return EOF;
  }
  size_t value;
  memcpy(&value, &reader->buffer[reader->pointer], sizeof(value));
  reader->pointer += sizeof(value);
  return value;
}

/** Read double word from reader and skip. */
static uint32_t read_next_dword(reader_t *reader) {
  if (reader->pointer + 4 > reader->size) {
    return EOF;
  }
  uint32_t value;
  memcpy(&value, &reader->buffer[reader->pointer], sizeof(value));
  reader->pointer += sizeof(value);
  return value;
}

/**
 * @brief read next qword from given buffer
 */
inline size_t read_curr_qword(reader_t *reader) {
  if (reader->pointer + 8 > reader->size) {
    return EOF;
  }
  size_t value;
  memcpy(&value, &reader->buffer[reader->pointer], sizeof(value));
  return value;
}

/** Read double word from reader. */
static uint32_t read_curr_dword(reader_t *reader) {
  if (reader->pointer + 4 > reader->size) {
    return EOF;
  }
  uint32_t value;
  memcpy(&value, &reader->buffer[reader->pointer], sizeof(value));
  return value;
}

/**
 * @brief Close the file, and unmap the file
 * @return void
 */
inline void close_file(reader_t *reader) {
#ifdef _WIN32
  UnmapViewOfFile(reader->buffer);
  CloseHandle(reader->file);
  // fclose(iptr);
#endif
#ifdef __linux__
  munmap((void *)reader->buffer, reader->size);
  close(reader->file_descriptor);
#endif
}

#endif
