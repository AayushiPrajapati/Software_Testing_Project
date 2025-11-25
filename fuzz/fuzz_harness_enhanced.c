#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "../include/hashmap.h"
#include "../include/avl_tree.h"
#include "../include/queue.h"
#include "../include/stack.h"
#include "../include/utils.h"

/* Enhanced Fuzz Harness with Edge Cases and Stress Testing */

/* Global state for persistent fuzzing */
static hashmap_t* g_hashmap = NULL;
static avl_tree_t* g_avl_tree = NULL;
static queue_t* g_queue = NULL;
static stack_t* g_stack = NULL;
static size_t g_iteration_count = 0;

/* Extended operation codes with edge case testing */
typedef enum {
    OP_HASHMAP_INSERT = 0x00,
    OP_HASHMAP_INSERT_MULTI = 0x01,
    OP_HASHMAP_DELETE = 0x02,
    OP_HASHMAP_DELETE_MULTI = 0x03,
    OP_HASHMAP_GET = 0x04,
    OP_HASHMAP_CLEAR = 0x05,
    OP_AVL_INSERT = 0x06,
    OP_AVL_INSERT_MULTI = 0x07,
    OP_AVL_DELETE = 0x08,
    OP_AVL_DELETE_MULTI = 0x09,
    OP_AVL_SEARCH = 0x0A,
    OP_AVL_CLEAR = 0x0B,
    OP_MIXED_INSERT = 0x0C,
    OP_MIXED_DELETE = 0x0D,
    OP_MIXED_SEARCH = 0x0E,
    OP_RESET_ALL = 0x0F,
    /* NEW: Edge case operations */
    OP_INSERT_BOUNDARY_VALUES = 0x10,
    OP_INSERT_SEQUENTIAL_ASC = 0x11,
    OP_INSERT_SEQUENTIAL_DESC = 0x12,
    OP_DELETE_ALL_REVERSE = 0x13,
    OP_STRESS_INSERT_DELETE_CYCLE = 0x14,
    OP_COLLISION_PATTERN = 0x15,
    OP_AVL_ROTATION_STRESS = 0x16,
    OP_RAPID_CLEAR_REFILL = 0x17,
    /* NEW: Queue operations */
    OP_QUEUE_ENQUEUE = 0x18,
    OP_QUEUE_DEQUEUE = 0x19,
    OP_QUEUE_PEEK = 0x1A,
    OP_QUEUE_CLEAR = 0x1B,
    /* NEW: Stack operations */
    OP_STACK_PUSH = 0x1C,
    OP_STACK_POP = 0x1D,
    OP_STACK_PEEK = 0x1E,
    OP_STACK_CLEAR = 0x1F
} operation_t;

/* Command structure for parsing input bytes */
typedef struct {
    uint8_t operation;     /* Byte 0: Operation type */
    int32_t key;           /* Bytes 1-4: Key */
    int32_t value;         /* Bytes 5-8: Value */
    uint16_t count;        /* Bytes 9-10: For multi-operations */
} command_t;

/* Initialize global data structures */
static void init_structures(void) {
    if (g_hashmap == NULL) {
        g_hashmap = hashmap_create(HASHMAP_INITIAL_CAPACITY);
    }
    
    if (g_avl_tree == NULL) {
        g_avl_tree = avl_create();
    }
    
    if (g_queue == NULL) {
        g_queue = queue_create();
    }
    
    if (g_stack == NULL) {
        g_stack = stack_create();
    }
}

/* Reset structures after many iterations to prevent memory exhaustion */
static void reset_structures(void) {
    if (g_hashmap != NULL) {
        hashmap_destroy(g_hashmap);
        g_hashmap = hashmap_create(HASHMAP_INITIAL_CAPACITY);
    }
    
    if (g_avl_tree != NULL) {
        avl_destroy(g_avl_tree);
        g_avl_tree = avl_create();
    }
    
    if (g_queue != NULL) {
        queue_destroy(g_queue);
        g_queue = queue_create();
    }
    
    if (g_stack != NULL) {
        stack_destroy(g_stack);
        g_stack = stack_create();
    }
    
    g_iteration_count = 0;
}

/* Parse command from input bytes */
static bool parse_command(const uint8_t* data, size_t size, command_t* cmd) {
    if (data == NULL || cmd == NULL || size < 1) {
        return false;
    }
    
    /* Byte 0: Operation */
    cmd->operation = data[0] & 0x1F;  /* Lower 5 bits for extended operations */
    
    /* Bytes 1-4: Key (default 0 if not enough bytes) */
    if (size >= 5) {
        memcpy(&cmd->key, &data[1], sizeof(int32_t));
    } else {
        cmd->key = 0;
    }
    
    /* Bytes 5-8: Value (default 0 if not enough bytes) */
    if (size >= 9) {
        memcpy(&cmd->value, &data[5], sizeof(int32_t));
    } else {
        cmd->value = 0;
    }
    
    /* Bytes 9-10: Count for multi-operations */
    if (size >= 11) {
        memcpy(&cmd->count, &data[9], sizeof(uint16_t));
        /* Limit count to prevent timeout */
        if (cmd->count > 100) {
            cmd->count = 100;
        }
    } else {
        cmd->count = 1;
    }
    
    return true;
}

/* Execute HashMap operations (original) */
static void execute_hashmap_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_HASHMAP_INSERT:
            hashmap_insert(g_hashmap, cmd->key, cmd->value);
            break;
            
        case OP_HASHMAP_INSERT_MULTI:
            for (uint16_t i = 0; i < cmd->count; i++) {
                hashmap_insert(g_hashmap, cmd->key + i, cmd->value + i);
            }
            break;
            
        case OP_HASHMAP_DELETE:
            hashmap_delete(g_hashmap, cmd->key);
            break;
            
        case OP_HASHMAP_DELETE_MULTI:
            for (uint16_t i = 0; i < cmd->count; i++) {
                hashmap_delete(g_hashmap, cmd->key + i);
            }
            break;
            
        case OP_HASHMAP_GET:
            hashmap_get(g_hashmap, cmd->key, &value);
            break;
            
        case OP_HASHMAP_CLEAR:
            hashmap_clear(g_hashmap);
            break;
            
        default:
            break;
    }
}

/* Execute AVL Tree operations (original) */
static void execute_avl_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_AVL_INSERT:
            avl_insert(g_avl_tree, cmd->key, cmd->value);
            break;
            
        case OP_AVL_INSERT_MULTI:
            for (uint16_t i = 0; i < cmd->count; i++) {
                avl_insert(g_avl_tree, cmd->key + i, cmd->value + i);
            }
            break;
            
        case OP_AVL_DELETE:
            avl_delete(g_avl_tree, cmd->key);
            break;
            
        case OP_AVL_DELETE_MULTI:
            for (uint16_t i = 0; i < cmd->count; i++) {
                avl_delete(g_avl_tree, cmd->key + i);
            }
            break;
            
        case OP_AVL_SEARCH:
            avl_search(g_avl_tree, cmd->key, &value);
            break;
            
        case OP_AVL_CLEAR:
            avl_clear(g_avl_tree);
            break;
            
        default:
            break;
    }
}

/* Execute mixed operations (original) */
static void execute_mixed_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_MIXED_INSERT:
            hashmap_insert(g_hashmap, cmd->key, cmd->value);
            avl_insert(g_avl_tree, cmd->key, cmd->value);
            break;
            
        case OP_MIXED_DELETE:
            hashmap_delete(g_hashmap, cmd->key);
            avl_delete(g_avl_tree, cmd->key);
            break;
            
        case OP_MIXED_SEARCH:
            hashmap_get(g_hashmap, cmd->key, &value);
            avl_search(g_avl_tree, cmd->key, &value);
            break;
            
        case OP_RESET_ALL:
            reset_structures();
            break;
            
        default:
            break;
    }
}

/* NEW: Execute edge case operations */
static void execute_edge_case_operation(command_t* cmd) {
    int value;
    int boundary_values[] = {INT_MIN, INT_MIN + 1, -1, 0, 1, INT_MAX - 1, INT_MAX};
    size_t boundary_count = sizeof(boundary_values) / sizeof(boundary_values[0]);
    
    switch (cmd->operation) {
        case OP_INSERT_BOUNDARY_VALUES:
            /* Test boundary values in both structures */
            for (size_t i = 0; i < boundary_count; i++) {
                hashmap_insert(g_hashmap, boundary_values[i], boundary_values[i]);
                avl_insert(g_avl_tree, boundary_values[i], boundary_values[i]);
            }
            break;
            
        case OP_INSERT_SEQUENTIAL_ASC:
            /* Insert sequential ascending keys (tests AVL rotations) */
            for (uint16_t i = 0; i < cmd->count && i < 50; i++) {
                int key = cmd->key + i;
                hashmap_insert(g_hashmap, key, key * 10);
                avl_insert(g_avl_tree, key, key * 10);
            }
            break;
            
        case OP_INSERT_SEQUENTIAL_DESC:
            /* Insert sequential descending keys (different rotation pattern) */
            for (uint16_t i = 0; i < cmd->count && i < 50; i++) {
                int key = cmd->key - i;
                hashmap_insert(g_hashmap, key, key * 10);
                avl_insert(g_avl_tree, key, key * 10);
            }
            break;
            
        case OP_DELETE_ALL_REVERSE:
            /* Delete in reverse order of insertion */
            for (uint16_t i = 0; i < cmd->count && i < 50; i++) {
                int key = cmd->key - i;
                hashmap_delete(g_hashmap, key);
                avl_delete(g_avl_tree, key);
            }
            break;
            
        case OP_STRESS_INSERT_DELETE_CYCLE:
            /* Rapidly insert and delete same keys (stress test) */
            for (uint16_t i = 0; i < cmd->count && i < 20; i++) {
                hashmap_insert(g_hashmap, cmd->key, cmd->value);
                avl_insert(g_avl_tree, cmd->key, cmd->value);
                hashmap_delete(g_hashmap, cmd->key);
                avl_delete(g_avl_tree, cmd->key);
            }
            break;
            
        case OP_COLLISION_PATTERN:
            /* Insert keys that may cause hash collisions */
            for (uint16_t i = 0; i < cmd->count && i < 30; i++) {
                /* Keys with same hash modulo small capacity */
                int key = cmd->key + (i * 16);  /* Likely to collide */
                hashmap_insert(g_hashmap, key, i);
            }
            break;
            
        case OP_AVL_ROTATION_STRESS: {
            /* Pattern that forces maximum rotations */
            /* Insert in zigzag pattern: 10, 5, 15, 3, 7, 13, 17... */
            int base = cmd->key;
            avl_insert(g_avl_tree, base, 0);
            avl_insert(g_avl_tree, base - 5, 1);
            avl_insert(g_avl_tree, base + 5, 2);
            avl_insert(g_avl_tree, base - 7, 3);
            avl_insert(g_avl_tree, base - 3, 4);
            avl_insert(g_avl_tree, base + 3, 5);
            avl_insert(g_avl_tree, base + 7, 6);
            break;
        }
            
        case OP_RAPID_CLEAR_REFILL:
            /* Clear and immediately refill (tests cleanup) */
            hashmap_clear(g_hashmap);
            avl_clear(g_avl_tree);
            for (uint16_t i = 0; i < cmd->count && i < 30; i++) {
                hashmap_insert(g_hashmap, i, i);
                avl_insert(g_avl_tree, i, i);
            }
            break;
            
        default:
            break;
    }
}

/* NEW: Execute queue operations */
static void execute_queue_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_QUEUE_ENQUEUE:
            queue_enqueue(g_queue, cmd->value);
            break;
            
        case OP_QUEUE_DEQUEUE:
            queue_dequeue(g_queue, &value);
            break;
            
        case OP_QUEUE_PEEK:
            queue_peek(g_queue, &value);
            break;
            
        case OP_QUEUE_CLEAR:
            queue_clear(g_queue);
            break;
            
        default:
            break;
    }
}

/* NEW: Execute stack operations */
static void execute_stack_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_STACK_PUSH:
            stack_push(g_stack, cmd->value);
            break;
            
        case OP_STACK_POP:
            stack_pop(g_stack, &value);
            break;
            
        case OP_STACK_PEEK:
            stack_peek(g_stack, &value);
            break;
            
        case OP_STACK_CLEAR:
            stack_clear(g_stack);
            break;
            
        default:
            break;
    }
}

/* Execute a command */
static void execute_command(command_t* cmd) {
    if (cmd == NULL) {
        return;
    }
    
    /* Dispatch based on operation type */
    if (cmd->operation <= OP_HASHMAP_CLEAR) {
        execute_hashmap_operation(cmd);
    } else if (cmd->operation <= OP_AVL_CLEAR) {
        execute_avl_operation(cmd);
    } else if (cmd->operation <= OP_RESET_ALL) {
        execute_mixed_operation(cmd);
    } else if (cmd->operation <= OP_RAPID_CLEAR_REFILL) {
        execute_edge_case_operation(cmd);
    } else if (cmd->operation <= OP_QUEUE_CLEAR) {
        execute_queue_operation(cmd);
    } else {
        execute_stack_operation(cmd);
    }
}

/* Process multiple commands from input stream */
static void process_commands(const uint8_t* data, size_t size) {
    size_t offset = 0;
    const size_t min_command_size = 11;
    
    while (offset + min_command_size <= size) {
        command_t cmd;
        
        if (parse_command(data + offset, size - offset, &cmd)) {
            execute_command(&cmd);
        }
        
        offset += min_command_size;
    }
    
    /* Process any remaining bytes as a partial command */
    if (offset < size) {
        command_t cmd;
        if (parse_command(data + offset, size - offset, &cmd)) {
            execute_command(&cmd);
        }
    }
}

/* LibFuzzer entry point */
int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (data == NULL || size == 0) {
        return 0;
    }
    
    init_structures();
    process_commands(data, size);
    
    g_iteration_count++;
    
    /* Reset structures periodically */
    if (g_iteration_count >= 1000 || 
        hashmap_size(g_hashmap) > 10000 ||
        avl_size(g_avl_tree) > 10000 ||
        queue_size(g_queue) > 10000 ||
        stack_size(g_stack) > 10000) {
        reset_structures();
    }
    
    return 0;
}

/* Custom mutator for better fuzzing */
size_t LLVMFuzzerCustomMutator(uint8_t* data, size_t size, 
                                size_t max_size, unsigned int seed) {
    if (size == 0 || max_size < 11) {
        return 0;
    }
    
    size_t cmd_count = size / 11;
    if (cmd_count == 0) {
        cmd_count = 1;
    }
    
    size_t cmd_index = seed % cmd_count;
    size_t cmd_offset = cmd_index * 11;
    
    if (cmd_offset < size) {
        /* Mutate operation byte (expanded to 5 bits) */
        data[cmd_offset] = (data[cmd_offset] & 0xE0) | (seed & 0x1F);
    }
    
    return size;
}

/* Standalone main for AFL++ (non-persistent mode) */
int main(int argc, char** argv) {
    /* Read from stdin */
    uint8_t buffer[4096];
    size_t length = fread(buffer, 1, sizeof(buffer), stdin);
    LLVMFuzzerTestOneInput(buffer, length);
    return 0;
}
