#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/hashmap.h"
#include "../include/avl_tree.h"
#include "../include/queue.h"
#include "../include/stack.h"
#include "../include/utils.h"

/* Global state for persistent fuzzing */
static hashmap_t* g_hashmap = NULL;
static avl_tree_t* g_avl_tree = NULL;
static queue_t* g_queue = NULL;
static stack_t* g_stack = NULL;
static size_t g_iteration_count = 0;

/* Operation codes */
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
    /* NEW: Queue operations */
    OP_QUEUE_ENQUEUE = 0x10,
    OP_QUEUE_DEQUEUE = 0x11,
    OP_QUEUE_PEEK = 0x12,
    OP_QUEUE_CLEAR = 0x13,
    /* NEW: Stack operations */
    OP_STACK_PUSH = 0x14,
    OP_STACK_POP = 0x15,
    OP_STACK_PEEK = 0x16,
    OP_STACK_CLEAR = 0x17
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
    cmd->operation = data[0] & 0x0F;  /* Lower 4 bits for operation */
    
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

/* Execute HashMap operations */
static void execute_hashmap_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_HASHMAP_INSERT:
            hashmap_insert(g_hashmap, cmd->key, cmd->value);
            break;
            
        case OP_HASHMAP_INSERT_MULTI:
            /* Insert multiple consecutive keys */
            for (uint16_t i = 0; i < cmd->count; i++) {
                hashmap_insert(g_hashmap, cmd->key + i, cmd->value + i);
            }
            break;
            
        case OP_HASHMAP_DELETE:
            hashmap_delete(g_hashmap, cmd->key);
            break;
            
        case OP_HASHMAP_DELETE_MULTI:
            /* Delete multiple consecutive keys */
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

/* Execute AVL Tree operations */
static void execute_avl_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_AVL_INSERT:
            avl_insert(g_avl_tree, cmd->key, cmd->value);
            break;
            
        case OP_AVL_INSERT_MULTI:
            /* Insert multiple consecutive keys (triggers rotations) */
            for (uint16_t i = 0; i < cmd->count; i++) {
                avl_insert(g_avl_tree, cmd->key + i, cmd->value + i);
            }
            break;
            
        case OP_AVL_DELETE:
            avl_delete(g_avl_tree, cmd->key);
            break;
            
        case OP_AVL_DELETE_MULTI:
            /* Delete multiple consecutive keys */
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

/* Execute mixed operations (both structures) */
static void execute_mixed_operation(command_t* cmd) {
    int value;
    
    switch (cmd->operation) {
        case OP_MIXED_INSERT:
            /* Insert same key-value in both structures */
            hashmap_insert(g_hashmap, cmd->key, cmd->value);
            avl_insert(g_avl_tree, cmd->key, cmd->value);
            break;
            
        case OP_MIXED_DELETE:
            /* Delete from both structures */
            hashmap_delete(g_hashmap, cmd->key);
            avl_delete(g_avl_tree, cmd->key);
            break;
            
        case OP_MIXED_SEARCH:
            /* Search in both structures */
            hashmap_get(g_hashmap, cmd->key, &value);
            avl_search(g_avl_tree, cmd->key, &value);
            break;
            
        case OP_RESET_ALL:
            /* Reset both structures */
            reset_structures();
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
    } else if (cmd->operation <= OP_QUEUE_CLEAR) {
        execute_queue_operation(cmd);
    } else {
        execute_stack_operation(cmd);
    }
}

/* Process multiple commands from input stream */
static void process_commands(const uint8_t* data, size_t size) {
    size_t offset = 0;
    const size_t min_command_size = 11;  /* Full command with count */
    
    while (offset + min_command_size <= size) {
        command_t cmd;
        
        if (parse_command(data + offset, size - offset, &cmd)) {
            execute_command(&cmd);
        }
        
        /* Move to next command */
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
    /* Ignore empty inputs */
    if (data == NULL || size == 0) {
        return 0;
    }
    
    /* Initialize structures on first call */
    init_structures();
    
    /* Process all commands in the input */
    process_commands(data, size);
    
    /* Increment iteration counter */
    g_iteration_count++;
    
    /* Periodically reset structures to prevent memory exhaustion */
    /* Reset every 1000 iterations or when structures get too large */
    if (g_iteration_count >= 1000 || 
        hashmap_size(g_hashmap) > 10000 ||
        avl_size(g_avl_tree) > 10000 ||
        queue_size(g_queue) > 10000 ||
        stack_size(g_stack) > 10000) {
        reset_structures();
    }
    
    return 0;
}

/* Optional: Custom mutator for better fuzzing (LibFuzzer feature) */
size_t LLVMFuzzerCustomMutator(uint8_t* data, size_t size, 
                                size_t max_size, unsigned int seed) {
    /* Simple mutator that ensures commands are well-formed */
    if (size == 0 || max_size < 11) {
        return 0;
    }
    
    /* Randomly mutate operation bytes while keeping structure */
    size_t cmd_count = size / 11;
    if (cmd_count == 0) {
        cmd_count = 1;
    }
    
    /* Mutate random command */
    size_t cmd_index = seed % cmd_count;
    size_t cmd_offset = cmd_index * 11;
    
    if (cmd_offset < size) {
        /* Mutate operation byte */
        data[cmd_offset] = (data[cmd_offset] & 0xF0) | (seed & 0x0F);
    }
    
    return size;
}
