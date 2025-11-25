#ifndef INTEGRITY_CHECK_H
#define INTEGRITY_CHECK_H

#include "hashmap.h"
#include "avl_tree.h"
#include <stdbool.h>

/* Integrity check results */
typedef struct {
    bool passed;
    char error_message[256];
    int error_code;
} integrity_result_t;

/* Error codes for integrity violations */
#define INTEGRITY_OK 0
#define INTEGRITY_AVL_NOT_BALANCED 1
#define INTEGRITY_AVL_BST_VIOLATION 2
#define INTEGRITY_AVL_HEIGHT_WRONG 3
#define INTEGRITY_AVL_KEY_LOST 4
#define INTEGRITY_HASHMAP_SIZE_MISMATCH 5
#define INTEGRITY_HASHMAP_KEY_LOST 6
#define INTEGRITY_HASHMAP_LOAD_FACTOR 7

/* Integrity check functions */
integrity_result_t check_avl_integrity(avl_tree_t* tree);
integrity_result_t check_hashmap_integrity(hashmap_t* map);

/* Specific checks */
bool verify_avl_balance(avl_tree_t* tree);
bool verify_avl_bst_property(avl_tree_t* tree);
bool verify_avl_heights(avl_tree_t* tree);

/* Check if a specific key is still findable after operations */
bool verify_key_exists(avl_tree_t* tree, int key, int expected_value);
bool verify_hashmap_key_exists(hashmap_t* map, int key, int expected_value);

#endif /* INTEGRITY_CHECK_H */
