#ifndef HASHMAP_H
#define HASHMAP_H

#include "utils.h"
#include <stddef.h>
#include <stdbool.h>

/* Default hash map parameters */
#define HASHMAP_INITIAL_CAPACITY 16
#define HASHMAP_LOAD_FACTOR_THRESHOLD 0.75
#define HASHMAP_RESIZE_FACTOR 2

/* Hash map entry structure (for separate chaining) */
typedef struct hashmap_entry {
    int key;
    int value;
    struct hashmap_entry* next;  /* For collision resolution via chaining */
} hashmap_entry_t;

/* Hash map structure */
typedef struct hashmap {
    hashmap_entry_t** buckets;   /* Array of bucket pointers */
    size_t capacity;              /* Total number of buckets */
    size_t size;                  /* Number of key-value pairs */
    size_t collision_count;       /* Statistics: number of collisions */
    size_t rehash_count;          /* Statistics: number of rehashes */
} hashmap_t;

/* Hash map lifecycle functions */
hashmap_t* hashmap_create(size_t initial_capacity);
void hashmap_destroy(hashmap_t* map);
void hashmap_clear(hashmap_t* map);

/* Hash map operations */
status_t hashmap_insert(hashmap_t* map, int key, int value);
status_t hashmap_get(hashmap_t* map, int key, int* value);
status_t hashmap_delete(hashmap_t* map, int key);
bool hashmap_contains(hashmap_t* map, int key);

/* Hash map utility functions */
size_t hashmap_size(hashmap_t* map);
size_t hashmap_capacity(hashmap_t* map);
double hashmap_load_factor(hashmap_t* map);
void hashmap_print_stats(hashmap_t* map);

/* Internal functions (exposed for testing) */
void hashmap_rehash(hashmap_t* map);
size_t hashmap_hash(hashmap_t* map, int key);

#endif /* HASHMAP_H */
