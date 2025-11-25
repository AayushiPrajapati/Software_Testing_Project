#include "hashmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Create a new hash map entry */
static hashmap_entry_t* hashmap_entry_create(int key, int value) {
    hashmap_entry_t* entry = (hashmap_entry_t*)safe_malloc(sizeof(hashmap_entry_t));
    entry->key = key;
    entry->value = value;
    entry->next = NULL;
    return entry;
}

/* Free a hash map entry */
static void hashmap_entry_destroy(hashmap_entry_t* entry) {
    safe_free(entry);
}

/* Hash function wrapper */
size_t hashmap_hash(hashmap_t* map, int key) {
    if (map == NULL || map->capacity == 0) {
        return 0;
    }
    return hash_int(key) % map->capacity;
}

/* Create a new hash map */
hashmap_t* hashmap_create(size_t initial_capacity) {
    if (initial_capacity == 0) {
        initial_capacity = HASHMAP_INITIAL_CAPACITY;
    }
    
    hashmap_t* map = (hashmap_t*)safe_malloc(sizeof(hashmap_t));
    map->capacity = initial_capacity;
    map->size = 0;
    map->collision_count = 0;
    map->rehash_count = 0;
    
    /* Allocate and initialize buckets */
    map->buckets = (hashmap_entry_t**)safe_calloc(initial_capacity, sizeof(hashmap_entry_t*));
    
    LOG_INFO("Created hash map with capacity %zu", initial_capacity);
    return map;
}

/* Destroy hash map and free all memory */
void hashmap_destroy(hashmap_t* map) {
    if (map == NULL) {
        return;
    }
    
    /* Free all entries in all buckets */
    for (size_t i = 0; i < map->capacity; i++) {
        hashmap_entry_t* entry = map->buckets[i];
        while (entry != NULL) {
            hashmap_entry_t* next = entry->next;
            hashmap_entry_destroy(entry);
            entry = next;
        }
    }
    
    /* Free buckets array */
    safe_free(map->buckets);
    
    LOG_INFO("Destroyed hash map (size=%zu, collisions=%zu, rehashes=%zu)", 
             map->size, map->collision_count, map->rehash_count);
    
    /* Free map structure */
    safe_free(map);
}

/* Clear all entries from hash map */
void hashmap_clear(hashmap_t* map) {
    if (map == NULL) {
        return;
    }
    
    for (size_t i = 0; i < map->capacity; i++) {
        hashmap_entry_t* entry = map->buckets[i];
        while (entry != NULL) {
            hashmap_entry_t* next = entry->next;
            hashmap_entry_destroy(entry);
            entry = next;
        }
        map->buckets[i] = NULL;
    }
    
    map->size = 0;
    LOG_INFO("Cleared hash map");
}

/* Calculate current load factor */
double hashmap_load_factor(hashmap_t* map) {
    if (map == NULL || map->capacity == 0) {
        return 0.0;
    }
    return (double)map->size / (double)map->capacity;
}

/* Rehash the entire map (resize and redistribute entries) */
void hashmap_rehash(hashmap_t* map) {
    if (map == NULL) {
        return;
    }
    
    size_t old_capacity = map->capacity;
    size_t new_capacity = old_capacity * HASHMAP_RESIZE_FACTOR;
    
    LOG_INFO("Rehashing map: %zu -> %zu buckets", old_capacity, new_capacity);
    
    /* Save old buckets */
    hashmap_entry_t** old_buckets = map->buckets;
    
    /* Allocate new buckets */
    map->buckets = (hashmap_entry_t**)safe_calloc(new_capacity, sizeof(hashmap_entry_t*));
    map->capacity = new_capacity;
    map->size = 0;  /* Will be recounted during rehashing */
    map->rehash_count++;
    
    /* Redistribute all entries to new buckets */
    for (size_t i = 0; i < old_capacity; i++) {
        hashmap_entry_t* entry = old_buckets[i];
        while (entry != NULL) {
            hashmap_entry_t* next = entry->next;
            
            /* Calculate new bucket index */
            size_t new_index = hashmap_hash(map, entry->key);
            
            /* Insert into new bucket (prepend to chain) */
            entry->next = map->buckets[new_index];
            map->buckets[new_index] = entry;
            map->size++;
            
            entry = next;
        }
    }
    
    /* Free old buckets array (entries were moved, not freed) */
    safe_free(old_buckets);
    
    LOG_INFO("Rehash complete: new load factor = %.2f", hashmap_load_factor(map));
}

/* Insert or update a key-value pair */
status_t hashmap_insert(hashmap_t* map, int key, int value) {
    if (map == NULL) {
        LOG_ERROR("Cannot insert into NULL map");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    /* Check if rehashing is needed */
    if (hashmap_load_factor(map) >= HASHMAP_LOAD_FACTOR_THRESHOLD) {
        LOG_DEBUG("Load factor %.2f exceeds threshold, triggering rehash", 
                  hashmap_load_factor(map));
        hashmap_rehash(map);
    }
    
    size_t index = hashmap_hash(map, key);
    hashmap_entry_t* entry = map->buckets[index];
    
    /* Check if key already exists (update value) */
    while (entry != NULL) {
        if (entry->key == key) {
            LOG_DEBUG("Updating existing key %d at bucket %zu", key, index);
            entry->value = value;
            return STATUS_OK;
        }
        entry = entry->next;
    }
    
    /* Key doesn't exist, insert new entry at head of chain */
    hashmap_entry_t* new_entry = hashmap_entry_create(key, value);
    new_entry->next = map->buckets[index];
    
    /* Track collision if bucket wasn't empty */
    if (map->buckets[index] != NULL) {
        map->collision_count++;
        LOG_DEBUG("Collision at bucket %zu (key=%d)", index, key);
    }
    
    map->buckets[index] = new_entry;
    map->size++;
    
    LOG_DEBUG("Inserted key %d at bucket %zu (size=%zu)", key, index, map->size);
    return STATUS_OK;
}

/* Get value for a key */
status_t hashmap_get(hashmap_t* map, int key, int* value) {
    if (map == NULL) {
        LOG_ERROR("Cannot get from NULL map");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (value == NULL) {
        LOG_ERROR("Output value pointer is NULL");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    size_t index = hashmap_hash(map, key);
    hashmap_entry_t* entry = map->buckets[index];
    
    /* Search through chain */
    while (entry != NULL) {
        if (entry->key == key) {
            *value = entry->value;
            LOG_DEBUG("Found key %d with value %d", key, *value);
            return STATUS_OK;
        }
        entry = entry->next;
    }
    
    LOG_DEBUG("Key %d not found", key);
    return STATUS_ERROR_NOT_FOUND;
}

/* Delete a key-value pair */
status_t hashmap_delete(hashmap_t* map, int key) {
    if (map == NULL) {
        LOG_ERROR("Cannot delete from NULL map");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    size_t index = hashmap_hash(map, key);
    hashmap_entry_t* entry = map->buckets[index];
    hashmap_entry_t* prev = NULL;
    
    /* Search for key in chain */
    while (entry != NULL) {
        if (entry->key == key) {
            /* Remove from chain */
            if (prev == NULL) {
                /* First entry in chain */
                map->buckets[index] = entry->next;
            } else {
                /* Middle or end of chain */
                prev->next = entry->next;
            }
            
            hashmap_entry_destroy(entry);
            map->size--;
            
            LOG_DEBUG("Deleted key %d from bucket %zu (size=%zu)", key, index, map->size);
            return STATUS_OK;
        }
        
        prev = entry;
        entry = entry->next;
    }
    
    LOG_DEBUG("Cannot delete: key %d not found", key);
    return STATUS_ERROR_NOT_FOUND;
}

/* Check if map contains a key */
bool hashmap_contains(hashmap_t* map, int key) {
    int dummy;
    return hashmap_get(map, key, &dummy) == STATUS_OK;
}

/* Get number of entries */
size_t hashmap_size(hashmap_t* map) {
    return (map != NULL) ? map->size : 0;
}

/* Get capacity (number of buckets) */
size_t hashmap_capacity(hashmap_t* map) {
    return (map != NULL) ? map->capacity : 0;
}

/* Print hash map statistics */
void hashmap_print_stats(hashmap_t* map) {
    if (map == NULL) {
        printf("Hash Map: NULL\n");
        return;
    }
    
    /* Calculate chain length statistics */
    size_t max_chain_length = 0;
    size_t total_chain_length = 0;
    size_t non_empty_buckets = 0;
    
    for (size_t i = 0; i < map->capacity; i++) {
        size_t chain_length = 0;
        hashmap_entry_t* entry = map->buckets[i];
        
        while (entry != NULL) {
            chain_length++;
            entry = entry->next;
        }
        
        if (chain_length > 0) {
            non_empty_buckets++;
            total_chain_length += chain_length;
            if (chain_length > max_chain_length) {
                max_chain_length = chain_length;
            }
        }
    }
    
    double avg_chain_length = (non_empty_buckets > 0) 
        ? (double)total_chain_length / (double)non_empty_buckets 
        : 0.0;
    
    printf("\n=== Hash Map Statistics ===\n");
    printf("Size (entries):      %zu\n", map->size);
    printf("Capacity (buckets):  %zu\n", map->capacity);
    printf("Load Factor:         %.2f%%\n", hashmap_load_factor(map) * 100.0);
    printf("Collision Count:     %zu\n", map->collision_count);
    printf("Rehash Count:        %zu\n", map->rehash_count);
    printf("Non-Empty Buckets:   %zu\n", non_empty_buckets);
    printf("Max Chain Length:    %zu\n", max_chain_length);
    printf("Avg Chain Length:    %.2f\n", avg_chain_length);
    printf("===========================\n\n");
}
