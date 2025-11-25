#include "utils.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Safe memory allocation with error checking */
void* safe_malloc(size_t size) {
    if (size == 0) {
        LOG_ERROR("Attempted to allocate 0 bytes");
        return NULL;
    }
    
    void* ptr = malloc(size);
    if (ptr == NULL) {
        LOG_ERROR("Failed to allocate %zu bytes", size);
        abort();  /* Critical error - cannot continue */
    }
    
    LOG_DEBUG("Allocated %zu bytes at %p", size, ptr);
    return ptr;
}

void* safe_calloc(size_t count, size_t size) {
    if (count == 0 || size == 0) {
        LOG_ERROR("Attempted to calloc with count=%zu, size=%zu", count, size);
        return NULL;
    }
    
    void* ptr = calloc(count, size);
    if (ptr == NULL) {
        LOG_ERROR("Failed to calloc %zu items of %zu bytes", count, size);
        abort();
    }
    
    LOG_DEBUG("Callocated %zu items of %zu bytes at %p", count, size, ptr);
    return ptr;
}

void* safe_realloc(void* ptr, size_t size) {
    if (size == 0) {
        LOG_ERROR("Attempted to realloc to 0 bytes");
        free(ptr);
        return NULL;
    }
    
    void* new_ptr = realloc(ptr, size);
    if (new_ptr == NULL) {
        LOG_ERROR("Failed to realloc to %zu bytes", size);
        abort();
    }
    
    LOG_DEBUG("Reallocated to %zu bytes, new ptr: %p (old: %p)", size, new_ptr, ptr);
    return new_ptr;
}

void safe_free(void* ptr) {
    if (ptr != NULL) {
        LOG_DEBUG("Freeing memory at %p", ptr);
        free(ptr);
    }
}

/* DJB2 hash function for integers */
uint32_t hash_int(int key) {
    uint32_t hash = 5381;
    uint8_t* bytes = (uint8_t*)&key;
    
    for (size_t i = 0; i < sizeof(int); i++) {
        hash = ((hash << 5) + hash) + bytes[i]; /* hash * 33 + byte */
    }
    
    return hash;
}

/* DJB2 hash function for strings */
uint32_t hash_string(const char* str) {
    if (str == NULL) {
        return 0;
    }
    
    uint32_t hash = 5381;
    int c;
    
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }
    
    return hash;
}

/* Integer comparison */
int int_compare(int a, int b) {
    if (a < b) return -1;
    if (a > b) return 1;
    return 0;
}

/* Maximum of two integers */
int max_int(int a, int b) {
    return (a > b) ? a : b;
}

/* Minimum of two integers */
int min_int(int a, int b) {
    return (a < b) ? a : b;
}
