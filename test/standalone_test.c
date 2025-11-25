#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/hashmap.h"
#include "../include/avl_tree.h"
#include "../include/utils.h"

/* Standalone test program that demonstrates data structure functionality
 * without requiring LibFuzzer. This allows testing on systems where
 * LibFuzzer is not available.
 */

/* Test hash map functionality */
void test_hashmap(void) {
    printf("=== Testing Hash Map ===\n\n");
    
    hashmap_t* map = hashmap_create(4);  /* Small initial capacity to trigger rehashing */
    
    printf("1. Inserting keys to trigger rehashing...\n");
    for (int i = 0; i < 20; i++) {
        hashmap_insert(map, i, i * 100);
        if (i == 3 || i == 7 || i == 15) {
            printf("   After %d insertions: ", i + 1);
            hashmap_print_stats(map);
        }
    }
    
    printf("\n2. Testing retrieval...\n");
    for (int i = 0; i < 5; i++) {
        int value;
        if (hashmap_get(map, i, &value) == STATUS_OK) {
            printf("   Key %d -> Value %d\n", i, value);
        }
    }
    
    printf("\n3. Testing deletion...\n");
    for (int i = 0; i < 5; i++) {
        hashmap_delete(map, i);
    }
    printf("   Deleted 5 keys\n");
    hashmap_print_stats(map);
    
    printf("\n4. Testing collision handling (inserting keys with same hash mod)...\n");
    size_t capacity = hashmap_capacity(map);
    for (int i = 0; i < 3; i++) {
        int key = 100 + i * capacity;  /* These will collide */
        hashmap_insert(map, key, key);
        printf("   Inserted key %d\n", key);
    }
    hashmap_print_stats(map);
    
    hashmap_destroy(map);
    printf("   Hash map destroyed successfully\n\n");
}

/* Callback for AVL tree traversal */
static void print_node(int key, int value, void* data) {
    (void)data;
    printf("(%d,%d) ", key, value);
}

/* Test AVL tree functionality */
void test_avl_tree(void) {
    printf("=== Testing AVL Tree ===\n\n");
    
    avl_tree_t* tree = avl_create();
    
    printf("1. Testing LL rotation (insert 3, 2, 1)...\n");
    avl_insert(tree, 3, 300);
    avl_insert(tree, 2, 200);
    avl_insert(tree, 1, 100);  /* Triggers LL rotation */
    avl_print_stats(tree);
    
    printf("2. Testing RR rotation (insert 4, 5)...\n");
    avl_insert(tree, 4, 400);
    avl_insert(tree, 5, 500);  /* Triggers RR rotation */
    avl_print_stats(tree);
    
    printf("3. Inserting more nodes to trigger complex rotations...\n");
    for (int i = 6; i <= 10; i++) {
        avl_insert(tree, i, i * 100);
    }
    avl_print_stats(tree);
    
    printf("4. Testing search...\n");
    for (int i = 1; i <= 5; i++) {
        int value;
        if (avl_search(tree, i, &value) == STATUS_OK) {
            printf("   Key %d -> Value %d\n", i, value);
        }
    }
    
    printf("\n5. Testing deletion with rebalancing...\n");
    avl_delete(tree, 3);
    avl_delete(tree, 2);
    printf("   Deleted keys 3 and 2\n");
    avl_print_stats(tree);
    
    printf("6. Testing traversal (in-order):\n   ");
    avl_traverse_inorder(tree, print_node, NULL);
    printf("\n\n");
    
    avl_destroy(tree);
    printf("   AVL tree destroyed successfully\n\n");
}

/* Simulate fuzzing-like stress test */
void stress_test(void) {
    printf("=== Stress Test (Fuzzing Simulation) ===\n\n");
    
    hashmap_t* map = hashmap_create(16);
    avl_tree_t* tree = avl_create();
    
    srand(time(NULL));
    
    printf("Performing 1000 random operations...\n");
    
    for (int i = 0; i < 1000; i++) {
        uint8_t op = rand() % 16;
        int key = rand() % 100;
        int value = rand() % 1000;
        
        switch (op) {
            case 0x00:  /* HashMap insert */
                hashmap_insert(map, key, value);
                break;
            case 0x02:  /* HashMap delete */
                hashmap_delete(map, key);
                break;
            case 0x04:  /* HashMap get */
                {
                    int dummy;
                    hashmap_get(map, key, &dummy);
                }
                break;
            case 0x06:  /* AVL insert */
                avl_insert(tree, key, value);
                break;
            case 0x08:  /* AVL delete */
                avl_delete(tree, key);
                break;
            case 0x0A:  /* AVL search */
                {
                    int dummy;
                    avl_search(tree, key, &dummy);
                }
                break;
            case 0x0C:  /* Mixed insert */
                hashmap_insert(map, key, value);
                avl_insert(tree, key, value);
                break;
            case 0x0D:  /* Mixed delete */
                hashmap_delete(map, key);
                avl_delete(tree, key);
                break;
        }
        
        if ((i + 1) % 200 == 0) {
            printf("   After %d operations:\n", i + 1);
            printf("     HashMap: %zu entries, %.2f load factor, %zu rehashes\n",
                   hashmap_size(map), hashmap_load_factor(map), map->rehash_count);
            printf("     AVL Tree: %zu nodes, height %d, %zu rotations\n",
                   avl_size(tree), avl_height(tree), tree->rotation_count);
        }
    }
    
    printf("\nFinal statistics:\n");
    hashmap_print_stats(map);
    avl_print_stats(tree);
    
    hashmap_destroy(map);
    avl_destroy(tree);
    printf("Stress test completed successfully!\n\n");
}

/* Main entry point */
int main(int argc, char** argv) {
    printf("\n");
    printf("===============================================\n");
    printf("  Data Structure Fuzzing Test Demonstration\n");
    printf("===============================================\n\n");
    
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        printf("Usage: %s [test_name]\n\n", argv[0]);
        printf("Available tests:\n");
        printf("  hashmap  - Test hash map functionality\n");
        printf("  avl      - Test AVL tree functionality\n");
        printf("  stress   - Run stress test (fuzzing simulation)\n");
        printf("  all      - Run all tests (default)\n\n");
        return 0;
    }
    
    const char* test = (argc > 1) ? argv[1] : "all";
    
    if (strcmp(test, "hashmap") == 0 || strcmp(test, "all") == 0) {
        test_hashmap();
    }
    
    if (strcmp(test, "avl") == 0 || strcmp(test, "all") == 0) {
        test_avl_tree();
    }
    
    if (strcmp(test, "stress") == 0 || strcmp(test, "all") == 0) {
        stress_test();
    }
    
    printf("===============================================\n");
    printf("  All tests completed successfully!\n");
    printf("===============================================\n\n");
    
    return 0;
}
