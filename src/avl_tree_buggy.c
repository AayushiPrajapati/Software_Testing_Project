/* AVL Tree with Intentional Logic Bug - For Demonstration Only
 * 
 * This version contains a SUBTLE LOGIC BUG that doesn't cause crashes
 * but violates data structure invariants. Compile with -DBUGGY_MODE
 * to enable the bug for demonstration purposes.
 */

#include "avl_tree.h"
#include <stdio.h>

#ifdef BUGGY_MODE

/* BUGGY VERSION: Forget to update height in specific rotation case
 * This creates a logic error where:
 * - The tree doesn't crash
 * - But heights are wrong
 * - Causing future rotations to fail
 * - Eventually a key becomes "lost" (unfindable)
 */

/* This is the buggy right rotation - forgets height update in edge case */
static avl_node_t* avl_rotate_right_buggy(avl_node_t* y) {
    avl_node_t* x = y->left;
    avl_node_t* B = x->right;
    
    /* Perform rotation */
    x->right = y;
    y->left = B;
    
    /* BUG: Update y's height */
    avl_node_update_height(y);
    
    /* BUG: Forget to update x's height in certain cases!
     * This happens rarely, making it hard to catch without fuzzing */
    if (B != NULL && B->height > 2) {
        /* Intentionally skip height update - BUG! */
        /* This violates the height invariant */
    } else {
        avl_node_update_height(x);
    }
    
    return x;
}

/* Another subtle bug: In deletion, forget to check if node became NULL */
static avl_node_t* avl_node_delete_buggy(avl_tree_t* tree, avl_node_t* node, int key, bool* deleted) {
    if (node == NULL) {
        *deleted = false;
        return NULL;
    }
    
    if (key < node->key) {
        node->left = avl_node_delete_buggy(tree, node->left, key, deleted);
    } else if (key > node->key) {
        node->right = avl_node_delete_buggy(tree, node->right, key, deleted);
    } else {
        *deleted = true;
        
        if (node->left == NULL) {
            avl_node_t* temp = node->right;
            free(node);
            return temp;
        } else if (node->right == NULL) {
            avl_node_t* temp = node->left;
            free(node);
            return temp;
        }
        
        /* Two children case */
        avl_node_t* successor = avl_node_find_min(node->right);
        node->key = successor->key;
        node->value = successor->value;
        
        bool dummy;
        node->right = avl_node_delete_buggy(tree, node->right, successor->key, &dummy);
        
        /* BUG: Forget to rebalance in this specific case when right subtree height is odd */
        if (avl_node_height(node->right) % 2 == 0) {
            return avl_node_rebalance(tree, node);
        } else {
            /* Skip rebalancing - BUG! */
            avl_node_update_height(node);
            return node;  /* Returns without rebalancing */
        }
    }
    
    return avl_node_rebalance(tree, node);
}

#endif /* BUGGY_MODE */

/* Note: These buggy functions would replace the correct ones when BUGGY_MODE is defined.
 * The bugs are subtle:
 * 1. Height not updated correctly in edge cases
 * 2. Rebalancing skipped in specific scenarios
 * 
 * Result:
 * - Tree doesn't crash (no memory errors)
 * - But becomes slightly imbalanced
 * - Heights are wrong
 * - Some keys become hard to find (BST property violated)
 * 
 * Integrity checks will catch this!
 * Fuzzing will find input sequences that trigger these edge cases!
 */
