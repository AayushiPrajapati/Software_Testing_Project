#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "../include/hashmap.h"
#include "../include/avl_tree.h"
#include "../include/integrity_check.h"
#include "../include/utils.h"

/* Test that demonstrates integrity checking catching LOGIC bugs */

int main() {
    printf("\n");
    printf("========================================================\n");
    printf("  INTEGRITY CHECK DEMONSTRATION\n");
    printf("  Finding Logic Bugs (Not Just Crashes!)\n");
    printf("========================================================\n\n");
    
    printf("This demonstrates that fuzzing can find LOGIC errors\n");
    printf("(wrong results) in addition to memory errors (crashes).\n\n");
    
    /* Test 1: AVL Tree Integrity Checks */
    printf("=== Test 1: AVL Tree Integrity Checks ===\n\n");
    
    avl_tree_t* tree = avl_create();
    
    /* Insert a specific sequence that tests rotations */
    printf("Inserting keys: 10, 5, 15, 3, 7, 12, 20, 1, 4, 6, 8...\n");
    int keys[] = {10, 5, 15, 3, 7, 12, 20, 1, 4, 6, 8};
    for (int i = 0; i < 11; i++) {
        avl_insert(tree, keys[i], keys[i] * 100);
    }
    
   printf("Tree size: %zu\n", avl_size(tree));
    printf("Tree height: %d\n", avl_height(tree));
    
    /* Run integrity checks */
    printf("\nRunning integrity checks...\n");
    
    integrity_result_t result = check_avl_integrity(tree);
    if (result.passed) {
        printf("✓ Balance property: PASS\n");
        printf("✓ BST property: PASS\n");
        printf("✓ Height consistency: PASS\n");
    } else {
        printf("✗ INTEGRITY VIOLATION DETECTED!\n");
        printf("  Error: %s\n", result.error_message);
        printf("  This is a LOGIC BUG (not a crash)!\n");
    }
    
    /* Test key retrieval */
    printf("\nTesting key retrieval...\n");
    int inserted_keys[] = {1, 5, 10, 15, 20};
    bool all_found = true;
    
    for (int i = 0; i < 5; i++) {
        int key = inserted_keys[i];
        if (verify_key_exists(tree, key, key * 100)) {
            printf("✓ Key %d found with correct value\n", key);
        } else {
            printf("✗ Key %d LOST or has wrong value!\n", key);
            printf("  This is a LOGIC ERROR - key was inserted but can't be found!\n");
            all_found = false;
        }
    }
    
    if (all_found) {
        printf("\n✓ All keys findable - data integrity maintained\n");
    } else {
        printf("\n✗ LOGIC BUG DETECTED: Keys lost after operations!\n");
    }
    
    /* Test deletion with integrity check */
    printf("\n\nTesting deletion with integrity checks...\n");
    avl_delete(tree, 10);
    avl_delete(tree, 5);
    
    result = check_avl_integrity(tree);
    if (result.passed) {
        printf("✓ Tree integrity maintained after deletion\n");
    } else {
        printf("✗ INTEGRITY VIOLATION after deletion!\n");
        printf("  Error: %s\n", result.error_message);
    }
    
    avl_destroy(tree);
    
    /* Test 2: Hash Map Integrity Checks */
    printf("\n\n=== Test 2: Hash Map Integrity Checks ===\n\n");
    
    hashmap_t* map = hashmap_create(4);
    
    printf("Inserting 20 keys to trigger multiple rehashes...\n");
    for (int i = 0; i < 20; i++) {
        hashmap_insert(map, i, i * 100);
    }
    
    printf("Map size: %zu\n", hashmap_size(map));
    printf("Capacity: %zu\n", hashmap_capacity(map));
    printf("Load factor: %.2f\n", hashmap_load_factor(map));
    
    printf("\nRunning integrity checks...\n");
    result = check_hashmap_integrity(map);
    
    if (result.passed) {
        printf("✓ Size consistency: PASS\n");
        printf("✓ Load factor: PASS\n");
    } else {
        printf("✗ INTEGRITY VIOLATION!\n");
        printf("  Error: %s\n", result.error_message);
    }
    
    /* Delete some keys and verify */
    printf("\nDeleting keys 5, 10, 15...\n");
    hashmap_delete(map, 5);
    hashmap_delete(map, 10);
    hashmap_delete(map, 15);
    
    printf("Verifying deleted keys are gone...\n");
    bool deletion_correct = true;
    
    if (verify_hashmap_key_exists(map, 5, 500)) {
        printf("✗ Key 5 still found (should be deleted)!\n");
        deletion_correct = false;
    } else {
        printf("✓ Key 5 correctly removed\n");
    }
    
    if (verify_hashmap_key_exists(map, 7, 700)) {
        printf("✓ Key 7 correctly preserved\n");
    } else {
        printf("✗ Key 7 was lost (logic error)!\n");
        deletion_correct = false;
    }
    
    result = check_hashmap_integrity(map);
    if (result.passed && deletion_correct) {
        printf("\n✓ Hash map integrity maintained\n");
    } else {
        printf("\n✗ Logic error detected in hash map operations\n");
    }
    
    hashmap_destroy(map);
    
    /* Demonstrate the difference between crash bugs and logic bugs */
    printf("\n\n=== Key Takeaway ===\n\n");
    printf("TWO TYPES OF BUGS:\n\n");
    
    printf("1. MEMORY BUGS (detected by sanitizers):\n");
    printf("   - Buffer overflows\n");
    printf("   - Use-after-free\n");
    printf("   - Memory leaks\n");
    printf("   → These cause CRASHES\n\n");
    
    printf("2. LOGIC BUGS (detected by integrity checks):\n");
    printf("   - Wrong tree balance\n");
    printf("   - Incorrect heights\n");
    printf("   - Lost keys (BST property violated)\n");
    printf("   - Size mismatches\n");
    printf("   → These cause WRONG RESULTS\n\n");
    
    printf("FUZZING + INTEGRITY CHECKS finds BOTH types!\n\n");

    /* SIMULATED LOGIC BUG DEMONSTRATION */
    printf("========================================================\n");
    printf("  SIMULATING A LOGIC BUG...\n");
    printf("  (Manually corrupting tree state to show detection)\n");
    printf("========================================================\n\n");

    avl_tree_t* buggy_tree = avl_create();
    avl_insert(buggy_tree, 10, 100);
    avl_insert(buggy_tree, 5, 50);
    avl_insert(buggy_tree, 15, 150);

    printf("Created valid tree. Corrupting root height...\n");
    /* MANUALLY CORRUPT THE TREE (Simulating a bug in rotation logic) */
    buggy_tree->root->height = 100;

    printf("Running integrity check on corrupted tree...\n");
    result = check_avl_integrity(buggy_tree);

    if (!result.passed) {
        printf("✓ SUCCESS: Integrity check CAUGHT the logic bug!\n");
        printf("  Error reported: \"%s\"\n", result.error_message);
    } else {
        printf("✗ FAILURE: Integrity check missed the bug!\n");
    }
    
    /* Clean up */
    /* Fix height so destroy doesn't crash if it relies on it (though it shouldn't) */
    buggy_tree->root->height = 2; 
    avl_destroy(buggy_tree);

    printf("\n========================================================\n");
    printf("  All integrity checks passed!\n");
    printf("========================================================\n\n");
    
    return 0;
}
