#include "integrity_check.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

/* Helper: Check if BST property is maintained in subtree */
static bool check_bst_property(avl_node_t* node, int min, int max) {
    if (node == NULL) {
        return true;
    }
    
    /* Check current node's key is within range */
    if (node->key <= min || node->key >= max) {
        return false;
    }
    
    /* Recursively check left and right subtrees */
    return check_bst_property(node->left, min, node->key) &&
           check_bst_property(node->right, node->key, max);
}

/* Helper: Check if heights are correct */
static bool check_heights(avl_node_t* node, int* height) {
    if (node == NULL) {
        *height = 0;
        return true;
    }
    
    int left_height, right_height;
    
    if (!check_heights(node->left, &left_height)) {
        return false;
    }
    if (!check_heights(node->right, &right_height)) {
        return false;
    }
    
    /* Check if stored height matches actual height */
    int actual_height = 1 + ((left_height > right_height) ? left_height : right_height);
    if (node->height != actual_height) {
        return false;
    }
    
    *height = actual_height;
    return true;
}

/* Helper: Check if tree is balanced */
static bool check_balance(avl_node_t* node) {
    if (node == NULL) {
        return true;
    }
    
    int left_height = avl_node_height(node->left);
    int right_height = avl_node_height(node->right);
    int balance_factor = left_height - right_height;
    
    /* AVL property: balance factor must be -1, 0, or 1 */
    if (balance_factor < -1 || balance_factor > 1) {
        return false;
    }
    
    /* Recursively check children */
    return check_balance(node->left) && check_balance(node->right);
}

/* Public API: Check AVL tree integrity */
integrity_result_t check_avl_integrity(avl_tree_t* tree) {
    integrity_result_t result;
    result.passed = true;
    result.error_code = INTEGRITY_OK;
    memset(result.error_message, 0, sizeof(result.error_message));
    
    if (tree == NULL) {
        return result;
    }
    
    /* Check 1: Balance property */
    if (!check_balance(tree->root)) {
        result.passed = false;
        result.error_code = INTEGRITY_AVL_NOT_BALANCED;
        snprintf(result.error_message, sizeof(result.error_message),
                "AVL tree is not balanced! Balance factor violation detected.");
        return result;
    }
    
    /* Check 2: BST property */
    if (!check_bst_property(tree->root, INT_MIN, INT_MAX)) {
        result.passed = false;
        result.error_code = INTEGRITY_AVL_BST_VIOLATION;
        snprintf(result.error_message, sizeof(result.error_message),
                "BST property violated! Keys not in sorted order.");
        return result;
    }
    
    /* Check 3: Height correctness */
    int height;
    if (!check_heights(tree->root, &height)) {
        result.passed = false;
        result.error_code = INTEGRITY_AVL_HEIGHT_WRONG;
        snprintf(result.error_message, sizeof(result.error_message),
                "Height values are incorrect! Height update bug detected.");
        return result;
    }
    
    return result;
}

/* Helper: Count actual entries in hash map */
static size_t count_hashmap_entries(hashmap_t* map) {
    size_t count = 0;
    
    for (size_t i = 0; i < map->capacity; i++) {
        hashmap_entry_t* entry = map->buckets[i];
        while (entry != NULL) {
            count++;
            entry = entry->next;
        }
    }
    
    return count;
}

/* Public API: Check hash map integrity */
integrity_result_t check_hashmap_integrity(hashmap_t* map) {
    integrity_result_t result;
    result.passed = true;
    result.error_code = INTEGRITY_OK;
    memset(result.error_message, 0, sizeof(result.error_message));
    
    if (map == NULL) {
        return result;
    }
    
    /* Check 1: Size matches actual count */
    size_t actual_count = count_hashmap_entries(map);
    if (actual_count != map->size) {
        result.passed = false;
        result.error_code = INTEGRITY_HASHMAP_SIZE_MISMATCH;
        snprintf(result.error_message, sizeof(result.error_message),
                "Size mismatch! Reported: %zu, Actual: %zu", map->size, actual_count);
        return result;
    }
    
    /* Check 2: Load factor is reasonable */
    double load_factor = hashmap_load_factor(map);
    if (load_factor > 1.5) {  /* Should never exceed this after rehashing */
        result.passed = false;
        result.error_code = INTEGRITY_HASHMAP_LOAD_FACTOR;
        snprintf(result.error_message, sizeof(result.error_message),
                "Load factor too high: %.2f (rehashing failed?)", load_factor);
        return result;
    }
    
    return result;
}

/* Verify specific key exists with expected value */
bool verify_key_exists(avl_tree_t* tree, int key, int expected_value) {
    int value;
    if (avl_search(tree, key, &value) != STATUS_OK) {
        return false;
    }
    return value == expected_value;
}

bool verify_hashmap_key_exists(hashmap_t* map, int key, int expected_value) {
    int value;
    if (hashmap_get(map, key, &value) != STATUS_OK) {
        return false;
    }
    return value == expected_value;
}

/* Public verification functions */
bool verify_avl_balance(avl_tree_t* tree) {
    if (tree == NULL) return true;
    return check_balance(tree->root);
}

bool verify_avl_bst_property(avl_tree_t* tree) {
    if (tree == NULL) return true;
    return check_bst_property(tree->root, INT_MIN, INT_MAX);
}

bool verify_avl_heights(avl_tree_t* tree) {
    if (tree == NULL) return true;
    int height;
    return check_heights(tree->root, &height);
}
