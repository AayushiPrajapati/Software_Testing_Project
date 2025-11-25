#ifndef AVL_TREE_H
#define AVL_TREE_H

#include "utils.h"
#include <stddef.h>
#include <stdbool.h>

/* AVL tree node structure */
typedef struct avl_node {
    int key;
    int value;
    int height;                  /* Height of node for balance calculation */
    struct avl_node* left;       /* Left child */
    struct avl_node* right;      /* Right child */
} avl_node_t;

/* AVL tree structure */
typedef struct avl_tree {
    avl_node_t* root;            /* Root node */
    size_t size;                 /* Number of nodes */
    size_t rotation_count;       /* Statistics: total rotations performed */
    size_t ll_rotation_count;    /* Left-Left rotations */
    size_t rr_rotation_count;    /* Right-Right rotations */
    size_t lr_rotation_count;    /* Left-Right rotations */
    size_t rl_rotation_count;    /* Right-Left rotations */
} avl_tree_t;

/* Traversal callback function type */
typedef void (*avl_traverse_callback_t)(int key, int value, void* user_data);

/* AVL tree lifecycle functions */
avl_tree_t* avl_create(void);
void avl_destroy(avl_tree_t* tree);
void avl_clear(avl_tree_t* tree);

/* AVL tree operations */
status_t avl_insert(avl_tree_t* tree, int key, int value);
status_t avl_delete(avl_tree_t* tree, int key);
status_t avl_search(avl_tree_t* tree, int key, int* value);
bool avl_contains(avl_tree_t* tree, int key);

/* AVL tree traversal operations */
void avl_traverse_inorder(avl_tree_t* tree, avl_traverse_callback_t callback, void* user_data);
void avl_traverse_preorder(avl_tree_t* tree, avl_traverse_callback_t callback, void* user_data);
void avl_traverse_postorder(avl_tree_t* tree, avl_traverse_callback_t callback, void* user_data);

/* AVL tree utility functions */
size_t avl_size(avl_tree_t* tree);
int avl_height(avl_tree_t* tree);
int avl_min(avl_tree_t* tree);
int avl_max(avl_tree_t* tree);
bool avl_is_balanced(avl_tree_t* tree);
void avl_print_stats(avl_tree_t* tree);

/* Internal node functions (exposed for testing) */
int avl_node_height(avl_node_t* node);
int avl_node_balance_factor(avl_node_t* node);

#endif /* AVL_TREE_H */
