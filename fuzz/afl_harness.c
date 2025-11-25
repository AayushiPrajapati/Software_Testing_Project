#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "../include/hashmap.h"
#include "../include/avl_tree.h"
#include "../include/utils.h"

/* AFL++ compatible fuzz harness
 * Reads input from stdin and executes commands on data structures
 * Compatible with both AFL and AFL++
 */

/* Global state for persistent fuzzing */
static hashmap_t* g_hashmap = NULL;
static avl_tree_t* g_avl_tree = NULL;

/* Operation codes - same as LibFuzzer harness for consistency */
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
    OP_RESET_ALL = 0x0F
} operation_t;

/* Command structure */
typedef struct {
    uint8_t operation;
    int32_t key;
    int32_t value;
    uint16_t count;
} command_t;

/* Initialize data structures */
static void init_structures(void) {
    if (g_hashmap == NULL) {
        g_hashmap = hashmap_create(HASHMAP_INITIAL_CAPACITY);
    }
    if (g_avl_tree == NULL) {
        g_avl_tree = avl_create();
    }
}

/* Reset structures */
static void reset_structures(void) {
    if (g_hashmap != NULL) {
        hashmap_destroy(g_hashmap);
    }
    if (g_avl_tree != NULL) {
        avl_destroy(g_avl_tree);
    }
    g_hashmap = NULL;
    g_avl_tree = NULL;
}

/* Parse command from bytes */
static int parse_command(const uint8_t* data, size_t size, command_t* cmd) {
    if (data == NULL || cmd == NULL || size < 1) {
        return 0;
    }
    
    cmd->operation = data[0] & 0x0F;
    
    if (size >= 5) {
        memcpy(&cmd->key, &data[1], sizeof(int32_t));
    } else {
        cmd->key = 0;
    }
    
    if (size >= 9) {
        memcpy(&cmd->value, &data[5], sizeof(int32_t));
    } else {
        cmd->value = 0;
    }
    
    if (size >= 11) {
        memcpy(&cmd->count, &data[9], sizeof(uint16_t));
        if (cmd->count > 100) {
            cmd->count = 100;
        }
    } else {
        cmd->count = 1;
    }
    
    return 1;
}

/* Execute HashMap operations */
static void execute_hashmap_op(command_t* cmd) {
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
    }
}

/* Execute AVL operations */
static void execute_avl_op(command_t* cmd) {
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
    }
}

/* Execute mixed operations */
static void execute_mixed_op(command_t* cmd) {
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
            init_structures();
            break;
    }
}

/* Execute command */
static void execute_command(command_t* cmd) {
    if (cmd->operation <= OP_HASHMAP_CLEAR) {
        execute_hashmap_op(cmd);
    } else if (cmd->operation <= OP_AVL_CLEAR) {
        execute_avl_op(cmd);
    } else {
        execute_mixed_op(cmd);
    }
}

/* Main fuzzing loop - reads from stdin */
int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    uint8_t buffer[65536];  /* 64KB max input */
    ssize_t bytes_read;
    
    /* Initialize structures */
    init_structures();
    
    /* Read input from stdin (AFL provides this) */
    bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));
    
    if (bytes_read <= 0) {
        reset_structures();
        return 0;
    }
    
    /* Process commands */
    size_t offset = 0;
    const size_t cmd_size = 11;
    
    while (offset + cmd_size <= (size_t)bytes_read) {
        command_t cmd;
        if (parse_command(buffer + offset, bytes_read - offset, &cmd)) {
            execute_command(&cmd);
        }
        offset += cmd_size;
    }
    
    /* Process remaining bytes */
    if (offset < (size_t)bytes_read) {
        command_t cmd;
        if (parse_command(buffer + offset, bytes_read - offset, &cmd)) {
            execute_command(&cmd);
        }
    }
    
    /* Cleanup */
    reset_structures();
    
    return 0;
}

/* Optional: AFL persistent mode for faster fuzzing
 * Uncomment this and the __AFL_LOOP below for persistent mode
 */
#ifdef __AFL_HAVE_MANUAL_CONTROL
__AFL_FUZZ_INIT();
#endif

/* Alternative main for AFL persistent mode (faster) */
#ifdef AFL_PERSISTENT_MODE
int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    init_structures();
    
    #ifdef __AFL_HAVE_MANUAL_CONTROL
    __AFL_INIT();
    #endif
    
    /* AFL persistent mode - loop 1000 times per fork */
    while (__AFL_LOOP(1000)) {
        uint8_t buffer[65536];
        ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));
        
        if (bytes_read <= 0) continue;
        
        /* Process commands */
        size_t offset = 0;
        const size_t cmd_size = 11;
        
        while (offset + cmd_size <= (size_t)bytes_read) {
            command_t cmd;
            if (parse_command(buffer + offset, bytes_read - offset, &cmd)) {
                execute_command(&cmd);
            }
            offset += cmd_size;
        }
        
        if (offset < (size_t)bytes_read) {
            command_t cmd;
            if (parse_command(buffer + offset, bytes_read - offset, &cmd)) {
                execute_command(&cmd);
            }
        }
        
        /* Periodically reset to prevent memory buildup */
        if (hashmap_size(g_hashmap) > 10000 || avl_size(g_avl_tree) > 10000) {
            reset_structures();
            init_structures();
        }
    }
    
    reset_structures();
    return 0;
}
#endif
