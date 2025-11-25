#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* Debug logging macros */
#ifdef DEBUG
    #define LOG_DEBUG(fmt, ...) fprintf(stderr, "[DEBUG] " fmt "\n", ##__VA_ARGS__)
    #define LOG_INFO(fmt, ...) fprintf(stderr, "[INFO] " fmt "\n", ##__VA_ARGS__)
    #define LOG_ERROR(fmt, ...) fprintf(stderr, "[ERROR] " fmt "\n", ##__VA_ARGS__)
#else
    #define LOG_DEBUG(fmt, ...)
    #define LOG_INFO(fmt, ...)
    #define LOG_ERROR(fmt, ...)
#endif

/* Error codes */
typedef enum {
    STATUS_OK = 0,
    STATUS_ERROR_NULL_POINTER = -1,
    STATUS_ERROR_OUT_OF_MEMORY = -2,
    STATUS_ERROR_INVALID_ARGUMENT = -3,
    STATUS_ERROR_NOT_FOUND = -4,
    STATUS_ERROR_ALREADY_EXISTS = -5,
    STATUS_ERROR_EMPTY = -6
} status_t;

/* Safe memory allocation wrapper */
void* safe_malloc(size_t size);
void* safe_calloc(size_t count, size_t size);
void* safe_realloc(void* ptr, size_t size);
void safe_free(void* ptr);

/* Hash function for integers */
uint32_t hash_int(int key);

/* Hash function for strings */
uint32_t hash_string(const char* str);

/* Utility functions */
int int_compare(int a, int b);
int max_int(int a, int b);
int min_int(int a, int b);

#endif /* UTILS_H */
