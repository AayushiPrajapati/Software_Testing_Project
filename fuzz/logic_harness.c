#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "avl_tree.h"
#include "integrity_check.h"

/* 
 * Logic Bug Fuzz Harness
 * 
 * This harness performs operations on an AVL tree and checks 
 * integrity after EVERY operation. If integrity is violated,
 * it forces a crash so AFL++ can detect it.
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
 * INTENTIONAL BUG INJECTION
 * We inject a bug that only happens with a specific sequence of operations
 * to demonstrate AFL++ finding it.
 */
void inject_subtle_bug(avl_tree_t* tree, int key) {
    /* Bug: If key is 42, corrupt the height of the root */
    if (key == 42 && tree->root) {
        tree->root->height = 100; /* Invalid height */
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *Data, size_t Size) {
    avl_tree_t* tree = avl_create();
    
    size_t offset = 0;
    while (offset < Size) {
        /* Read opcode (1 byte) */
        uint8_t opcode = Data[offset++];
        
        /* Read key (4 bytes) */
        if (offset + sizeof(int) > Size) break;
        int key;
        memcpy(&key, Data + offset, sizeof(int));
        offset += sizeof(int);
        
        /* Perform operation */
        if (opcode % 2 == 0) {
            avl_insert(tree, key, key);
            /* Inject our "hidden" bug */
            inject_subtle_bug(tree, key);
        } else {
            avl_delete(tree, key);
        }
        
        /* CRITICAL: Check integrity after every step */
        assert_integrity(tree);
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
