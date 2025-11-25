/* BUGGY VERSION - Use-After-Free Bug in AVL Tree Delete
 * This version intentionally contains a memory bug that fuzzing will detect
 */

#include "avl_tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* ... Keep all the existing code the same until avl_node_delete function ... */

/* BUGGY VERSION: Recursive delete helper with use-after-free bug */
static avl_node_t* avl_node_delete_buggy(avl_tree_t* tree, avl_node_t* node, int key, bool* deleted) {
    if (node == NULL) {
        *deleted = false;
        return NULL;
    }
    
    /* Recursive search and delete */
    if (key < node->key) {
        node->left = avl_node_delete_buggy(tree, node->left, key, deleted);
    } else if (key > node->key) {
        node->right = avl_node_delete_buggy(tree, node->right, key, deleted);
    } else {
        /* Found node to delete */
        *deleted = true;
        
        /* Case 1: Node with only one child or no child */
        if (node->left == NULL) {
            avl_node_t* temp = node->right;
            safe_free(node);
            return temp;
        } else if (node->right == NULL) {
            avl_node_t* temp = node->left;
            safe_free(node);
            return temp;
        }
        
        /* Case 2: Node with two children - THIS IS WHERE THE BUG IS */
        /* Get inorder successor (smallest in right subtree) */
        avl_node_t* successor = avl_node_find_min(node->right);
        
        /* Copy successor's data to this node */
        node->key = successor->key;
        node->value = successor->value;
        
        /* BUG: Use successor after recursive delete might free it */
        bool dummy_deleted = false;
        node->right = avl_node_delete_buggy(tree, node->right, successor->key, &dummy_deleted);
        
        /* BUG: Using node->height after node might have been freed in recursion
         * This can cause use-after-free in certain deletion patterns */
        if (node->right == NULL) {
            /* Potential use-after-free: accessing freed memory */
            node->height = 1 + avl_node_height(node->left);
        }
    }
    
    /* Rebalance and return */
    return avl_node_rebalance(tree, node);
}

/* This demonstrates another memory bug: buffer overflow in batch insert */
static void buggy_batch_insert(avl_tree_t* tree, int start_key, int count) {
    /* BUG: Fixed-size array but count is not bounded */
    int buffer[10];  /* Only space for 10 items */
    
    /* BUG: If count > 10, this will overflow the buffer */
    for (int i = 0; i < count; i++) {
        buffer[i] = start_key + i;  /* Potential buffer overflow */
    }
    
    /* Insert from buffer */
    for (int i = 0; i < count && i < 10; i++) {
        avl_insert(tree, buffer[i], buffer[i] * 100);
    }
}
