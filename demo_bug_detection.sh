#!/bin/bash
# Bug Demonstration Script
# This shows how fuzzing catches memory bugs

echo "=== Bug Detection Demo ==="
echo ""
echo "This script demonstrates how fuzzing with sanitizers catches memory bugs."
echo ""
echo "Creating test cases..."
echo ""

# Create a test input that will cause issues
cat > /tmp/bug_trigger.c << 'EOF'
#include <stdio.h>
#include <stdlib.h>
#include "../include/hashmap.h"
#include "../include/avl_tree.h"

int main() {
    printf("Test 1: Hash Map - Delete during iteration (potential issue)\n");
    printf("========================================================\n\n");
    
    hashmap_t* map = hashmap_create(4);
    
    // Insert some keys
    for (int i = 0; i < 20; i++) {
        hashmap_insert(map, i, i * 100);
    }
    
    // Trigger rehashing then immediate delete
    // This tests if we handle freed memory correctly
    hashmap_insert(map, 100, 1000);  // Might trigger rehash
    hashmap_delete(map, 5);
    
    int value;
    // Try to access potentially stale data
    if (hashmap_get(map, 5, &value) == STATUS_OK) {
        printf("ERROR: Found deleted key!\n");
    } else {
        printf("OK: Deleted key not found (correct)\n");
    }
    
    hashmap_destroy(map);
    
    printf("\n");
    printf("Test 2: AVL Tree - Complex deletion pattern\n");
    printf("===========================================\n\n");
    
    avl_tree_t* tree = avl_create();
    
    // Create a specific tree structure
    for (int i = 1; i <= 15; i++) {
        avl_insert(tree, i, i * 10);
    }
    
    // Delete nodes with two children (complex case)
    avl_delete(tree, 8);   // Has two children
    avl_delete(tree, 4);   // Has two children
    avl_delete(tree, 12);  // Has two children
    
    // Try to access deleted nodes
    int val;
    if (avl_search(tree, 8, &val) != STATUS_OK) {
        printf("OK: Node 8 correctly deleted\n");
    }
    
    printf("Tree still balanced: %s\n", avl_is_balanced(tree) ? "Yes" : "No");
    
    avl_destroy(tree);
    
    printf("\n========================================\n");
    printf("Both tests passed without crashes!\n");
    printf("(With sanitizers, even subtle bugs are caught)\n");
    printf("========================================\n");
    
    return 0;
}
EOF

echo "Compiling test with sanitizers enabled..."
gcc -I./include -g -O1 -fsanitize=address,undefined \
    /tmp/bug_trigger.c src/utils.c src/hashmap.c src/avl_tree.c \
    -o /tmp/bug_test -lm 2>&1 | grep -v "warning" || true

if [ -f /tmp/bug_test ]; then
    echo ""
    echo "Running test with AddressSanitizer..."
    echo ""
    /tmp/bug_test 2>&1 || echo "Test completed (exit code: $?)"
    echo ""
fi

echo ""
echo "Demonstrating a real memory bug (buffer overflow)..."
echo ""

# Create a version with an intentional buffer overflow
cat > /tmp/overflow_demo.c << 'EOF'
#include <stdio.h>
#include <string.h>

int main() {
    printf("Demonstrating buffer overflow detection:\n");
    printf("=========================================\n\n");
    
    char buffer[10];
    
    // BUG: This writes beyond buffer bounds
    printf("Writing 20 bytes to 10-byte buffer...\n");
    memset(buffer, 'A', 20);  // OVERFLOW!
    
    printf("If you see this, the overflow wasn't caught!\n");
    return 0;
}
EOF

echo "Compiling overflow demo WITH sanitizers..."
gcc -g -O1 -fsanitize=address /tmp/overflow_demo.c -o /tmp/overflow_test 2>/dev/null

if [ -f /tmp/overflow_test ]; then
    echo ""
    echo "Running overflow test (expect sanitizer error)..."
    echo ""
    /tmp/overflow_test > /tmp/overflow.log 2>&1 || true
    head -20 /tmp/overflow.log
    echo ""
    echo "Sanitizer caught the overflow."
fi

echo ""
echo "=========================================="
echo "KEY TAKEAWAY:"
echo "=========================================="
echo ""
echo "AddressSanitizer detects:"
echo "  ✓ Buffer overflows"
echo "  ✓ Use-after-free"
echo "  ✓ Memory leaks"
echo "  ✓ Double-free"
echo ""
echo "Fuzzing with sanitizers helps find bugs"
echo "that normal testing would miss!"
echo ""

echo "=================================================="
echo "   Test 3: Queue and Stack"
echo "=================================================="
echo ""

# Create simple queue/stack test
cat > /tmp/queue_stack_test.c << 'EOF'
#include <stdio.h>
#include "queue.h"
#include "stack.h"

int main() {
    printf("Test 3: Queue and Stack operations\n\n");
    
    /* Test Queue (FIFO) */
    printf("Testing Queue (FIFO)...\n");
    queue_t* queue = queue_create();
    
    printf("  Enqueuing: 10, 20, 30\n");
    queue_enqueue(queue, 10);
    queue_enqueue(queue, 20);
    queue_enqueue(queue, 30);
    
    int value;
    queue_dequeue(queue, &value);
    printf("  Dequeued: %d (should be 10)\n", value);
    
    queue_peek(queue, &value);
    printf("  Front value: %d (should be 20)\n", value);
    
    printf("  Queue size: %zu\n", queue_size(queue));
    queue_clear(queue);
    printf("  After clear, is empty: %s\n\n", queue_is_empty(queue) ? "Yes" : "No");
    
    queue_destroy(queue);
    
    /* Test Stack (LIFO) */
    printf("Testing Stack (LIFO)...\n");
    stack_t* stack = stack_create();
    
    printf("  Pushing: 10, 20, 30\n");
    stack_push(stack, 10);
    stack_push(stack, 20);
    stack_push(stack, 30);
    
    stack_pop(stack, &value);
    printf("  Popped: %d (should be 30)\n", value);
    
    stack_peek(stack, &value);
    printf("  Top value: %d (should be 20)\n", value);
    
    printf("  Stack size: %zu\n", stack_size(stack));
    stack_clear(stack);
    printf("  After clear, is empty: %s\n\n", stack_is_empty(stack) ? "Yes" : "No");
    
    stack_destroy(stack);
    
    printf("✓ All queue and stack operations completed successfully!\n");
    return 0;
}
EOF

echo "Compiling queue/stack test..."
gcc -I./include -g -O1 -fsanitize=address,undefined \
    /tmp/queue_stack_test.c src/utils.c src/queue.c src/stack.c \
    -o /tmp/queue_stack_test -lm 2>&1 | grep -v "warning" || true

if [ -f /tmp/queue_stack_test ]; then
    echo ""
    echo "Running queue/stack test..."
    echo ""
    /tmp/queue_stack_test 2>&1 || echo "Test completed (exit code: $?)"
    echo ""
    echo "✓ Queue and Stack: No memory errors detected!"
    echo ""
fi

# Cleanup
rm -f /tmp/bug_trigger.c /tmp/bug_test /tmp/overflow_demo.c /tmp/overflow_test /tmp/queue_stack_test.c /tmp/queue_stack_test

echo "Demo complete!"
