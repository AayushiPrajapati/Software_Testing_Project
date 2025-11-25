#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include "avl_tree.h"
#include "integrity_check.h"

/* 
 * Enhanced Logic Bug Fuzz Harness
 * 
 * This harness performs operations on an AVL tree and checks 
 * integrity after EVERY operation. If integrity is violated,
 * it forces a crash so AFL++ can detect it.
 * 
 * ENHANCED: Tests more realistic scenarios that could cause logic bugs
 */

/* Force a crash if integrity check fails */
void assert_integrity(avl_tree_t* tree) {
    integrity_result_t result = check_avl_integrity(tree);
    if (!result.passed) {
        /* LOGIC BUG DETECTED! Force a crash so AFL++ sees it */
        fprintf(stderr, "LOGIC BUG CAUGHT: %s\n", result.error_message);
        abort(); 
    }
}

/* 
 * INTENTIONAL BUG INJECTION #1 (Original - keep for compatibility)
 * We inject a bug that only happens with a specific sequence of operations
 * to demonstrate AFL++ finding it.
 */
void inject_subtle_bug_original(avl_tree_t* tree, int key) {
    /* Bug: If key is 42, corrupt the height of the root */
    if (key == 42 && tree->root) {
        tree->root->height = 100; /* Invalid height */
    }
}

/*
 * INTENTIONAL BUG INJECTION #2 (New - more realistic)
 * Simulates a bug in balance factor calculation after deletion
 */
void inject_deletion_bug(avl_tree_t* tree, int key) {
    /* Bug: After deleting key divisible by 7, corrupt a node's height */
    if (key % 7 == 0 && tree->root && tree->root->left) {
        tree->root->left->height = -1; /* Invalid negative height */
    }
}

/*
 * INTENTIONAL BUG INJECTION #3 (New - boundary condition)
 * Simulates incorrect handling of INT_MAX/INT_MIN
 */
void inject_boundary_bug(avl_tree_t* tree, int key) {
    /* Bug: Overflow in height calculation for extreme values */
    if ((key == INT_MAX || key == INT_MIN) && tree->root) {
        if (tree->root->right) {
            tree->root->right->height = INT_MAX; /* Overflow */
        }
    }
}

/*
 * INTENTIONAL BUG INJECTION #4 (New - sequential pattern)
 * Simulates bug in rotation logic triggered by sequential inserts
 */
void inject_rotation_bug(avl_tree_t* tree, int key, int prev_key, int* sequential_count) {
    /* Bug: After 5 sequential inserts, corrupt balance */
    if (key == prev_key + 1) {
        (*sequential_count)++;
        if (*sequential_count >= 5 && tree->root) {
            /* Simulate incorrect rotation by corrupting height */
            tree->root->height = 0; /* Invalid for non-leaf */
        }
    } else {
        *sequential_count = 0;
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
    avl_tree_t* tree = avl_create();
    
    int prev_key = 0;
    int sequential_count = 0;
    
    size_t offset = 0;
    while (offset < Size) {
        /* Read opcode (1 byte) */
        uint8_t opcode = Data[offset++];
        
        /* Read key (4 bytes) */
        if (offset + sizeof(int) > Size) break;
        int key;
        memcpy(&key, Data + offset, sizeof(int));
        offset += sizeof(int);
        
        /* Perform operation based on opcode */
        uint8_t op_type = opcode % 4;
        
        if (op_type == 0) {
            /* INSERT */
            avl_insert(tree, key, key);
            
            /* Inject bugs (keeping original + adding new ones) */
            inject_subtle_bug_original(tree, key);
            inject_boundary_bug(tree, key);
            inject_rotation_bug(tree, key, prev_key, &sequential_count);
            
        } else if (op_type == 1) {
            /* DELETE */
            avl_delete(tree, key);
            
            /* Inject deletion-specific bugs */
            inject_deletion_bug(tree, key);
            
        } else if (op_type == 2) {
            /* SEARCH (no bugs injected, just exercise the code) */
            int value;
            avl_search(tree, key, &value);
            
        } else {
            /* CLEAR */
            avl_clear(tree);
            sequential_count = 0;
        }
        
        /* CRITICAL: Check integrity after every step */
        assert_integrity(tree);
        
        prev_key = key;
    }
    
    avl_destroy(tree);
    return 0;
}

/* Standalone main for AFL++ (non-persistent mode) */
int main(int argc, char** argv) {
    /* Read from stdin */
    uint8_t buffer[4096];
    size_t length = fread(buffer, 1, sizeof(buffer), stdin);
    LLVMFuzzerTestOneInput(buffer, length);
    return 0;
}
