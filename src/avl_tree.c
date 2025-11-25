#include "avl_tree.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* Create a new AVL tree node */
static avl_node_t* avl_node_create(int key, int value) {
    avl_node_t* node = (avl_node_t*)safe_malloc(sizeof(avl_node_t));
    node->key = key;
    node->value = value;
    node->height = 1;  /* New node has height 1 */
    node->left = NULL;
    node->right = NULL;
    return node;
}

/* Get height of a node (NULL nodes have height 0) */
int avl_node_height(avl_node_t* node) {
    return (node == NULL) ? 0 : node->height;
}

/* Calculate balance factor of a node */
int avl_node_balance_factor(avl_node_t* node) {
    if (node == NULL) {
        return 0;
    }
    return avl_node_height(node->left) - avl_node_height(node->right);
}

/* Update height of a node based on children */
static void avl_node_update_height(avl_node_t* node) {
    if (node != NULL) {
        int left_height = avl_node_height(node->left);
        int right_height = avl_node_height(node->right);
        node->height = 1 + max_int(left_height, right_height);
    }
}

/* Right rotation (LL case)
 *       y                x
 *      / \              / \
 *     x   C    =>      A   y
 *    / \                  / \
 *   A   B                B   C
 */
static avl_node_t* avl_rotate_right(avl_node_t* y) {
    avl_node_t* x = y->left;
    avl_node_t* B = x->right;
    
    /* Perform rotation */
    x->right = y;
    y->left = B;
    
    /* Update heights */
    avl_node_update_height(y);
    avl_node_update_height(x);
    
    LOG_DEBUG("Right rotation: node %d", y->key);
    return x;
}

/* Left rotation (RR case)
 *     x                y
 *    / \              / \
 *   A   y      =>    x   C
 *      / \          / \
 *     B   C        A   B
 */
static avl_node_t* avl_rotate_left(avl_node_t* x) {
    avl_node_t* y = x->right;
    avl_node_t* B = y->left;
    
    /* Perform rotation */
    y->left = x;
    x->right = B;
    
    /* Update heights */
    avl_node_update_height(x);
    avl_node_update_height(y);
    
    LOG_DEBUG("Left rotation: node %d", x->key);
    return y;
}

/* Rebalance a node after insertion/deletion */
static avl_node_t* avl_node_rebalance(avl_tree_t* tree, avl_node_t* node) {
    if (node == NULL) {
        return NULL;
    }
    
    /* Update height */
    avl_node_update_height(node);
    
    /* Get balance factor */
    int balance = avl_node_balance_factor(node);
    
    /* Left-Left case (Right rotation) */
    if (balance > 1 && avl_node_balance_factor(node->left) >= 0) {
        LOG_DEBUG("LL case detected at node %d", node->key);
        tree->ll_rotation_count++;
        tree->rotation_count++;
        return avl_rotate_right(node);
    }
    
    /* Right-Right case (Left rotation) */
    if (balance < -1 && avl_node_balance_factor(node->right) <= 0) {
        LOG_DEBUG("RR case detected at node %d", node->key);
        tree->rr_rotation_count++;
        tree->rotation_count++;
        return avl_rotate_left(node);
    }
    
    /* Left-Right case (Left rotation on left child, then Right rotation) */
    if (balance > 1 && avl_node_balance_factor(node->left) < 0) {
        LOG_DEBUG("LR case detected at node %d", node->key);
        tree->lr_rotation_count++;
        tree->rotation_count++;
        node->left = avl_rotate_left(node->left);
        return avl_rotate_right(node);
    }
    
    /* Right-Left case (Right rotation on right child, then Left rotation) */
    if (balance < -1 && avl_node_balance_factor(node->right) > 0) {
        LOG_DEBUG("RL case detected at node %d", node->key);
        tree->rl_rotation_count++;
        tree->rotation_count++;
        node->right = avl_rotate_right(node->right);
        return avl_rotate_left(node);
    }
    
    /* Node is balanced */
    return node;
}

/* Recursive insert helper */
static avl_node_t* avl_node_insert(avl_tree_t* tree, avl_node_t* node, int key, int value, bool* inserted) {
    /* Base case: create new node */
    if (node == NULL) {
        *inserted = true;
        LOG_DEBUG("Inserting new node with key %d", key);
        return avl_node_create(key, value);
    }
    
    /* Recursive insertion */
    if (key < node->key) {
        node->left = avl_node_insert(tree, node->left, key, value, inserted);
    } else if (key > node->key) {
        node->right = avl_node_insert(tree, node->right, key, value, inserted);
    } else {
        /* Key already exists, update value */
        LOG_DEBUG("Updating existing key %d", key);
        node->value = value;
        *inserted = false;
        return node;
    }
    
    /* Rebalance and return */
    return avl_node_rebalance(tree, node);
}

/* Find node with minimum key in subtree */
static avl_node_t* avl_node_find_min(avl_node_t* node) {
    while (node != NULL && node->left != NULL) {
        node = node->left;
    }
    return node;
}

/* Find node with maximum key in subtree */
static avl_node_t* avl_node_find_max(avl_node_t* node) {
    while (node != NULL && node->right != NULL) {
        node = node->right;
    }
    return node;
}

/* Recursive delete helper */
static avl_node_t* avl_node_delete(avl_tree_t* tree, avl_node_t* node, int key, bool* deleted) {
    if (node == NULL) {
        *deleted = false;
        return NULL;
    }
    
    /* Recursive search and delete */
    if (key < node->key) {
        node->left = avl_node_delete(tree, node->left, key, deleted);
    } else if (key > node->key) {
        node->right = avl_node_delete(tree, node->right, key, deleted);
    } else {
        /* Found node to delete */
        *deleted = true;
        LOG_DEBUG("Deleting node with key %d", key);
        
        /* Case 1: Node with only one child or no child */
        if (node->left == NULL) {
            avl_node_t* temp = node->right;
            safe_free(node);
            return temp;
        } else if (node->right == NULL) {
            avl_node_t* temp = node->left;
            safe_free(node);
            return temp;
        }
        
        /* Case 2: Node with two children */
        /* Get inorder successor (smallest in right subtree) */
        avl_node_t* successor = avl_node_find_min(node->right);
        
        /* Copy successor's data to this node */
        node->key = successor->key;
        node->value = successor->value;
        
        /* Delete the successor */
        bool dummy_deleted = false;
        node->right = avl_node_delete(tree, node->right, successor->key, &dummy_deleted);
    }
    
    /* Rebalance and return */
    return avl_node_rebalance(tree, node);
}

/* Recursive search helper */
static avl_node_t* avl_node_search(avl_node_t* node, int key) {
    if (node == NULL) {
        return NULL;
    }
    
    if (key < node->key) {
        return avl_node_search(node->left, key);
    } else if (key > node->key) {
        return avl_node_search(node->right, key);
    } else {
        return node;
    }
}

/* Recursive destroy helper */
static void avl_node_destroy_recursive(avl_node_t* node) {
    if (node == NULL) {
        return;
    }
    
    avl_node_destroy_recursive(node->left);
    avl_node_destroy_recursive(node->right);
    safe_free(node);
}

/* Recursive traversal helpers */
static void avl_node_traverse_inorder(avl_node_t* node, avl_traverse_callback_t callback, void* user_data) {
    if (node == NULL) {
        return;
    }
    
    avl_node_traverse_inorder(node->left, callback, user_data);
    callback(node->key, node->value, user_data);
    avl_node_traverse_inorder(node->right, callback, user_data);
}

static void avl_node_traverse_preorder(avl_node_t* node, avl_traverse_callback_t callback, void* user_data) {
    if (node == NULL) {
        return;
    }
    
    callback(node->key, node->value, user_data);
    avl_node_traverse_preorder(node->left, callback, user_data);
    avl_node_traverse_preorder(node->right, callback, user_data);
}

static void avl_node_traverse_postorder(avl_node_t* node, avl_traverse_callback_t callback, void* user_data) {
    if (node == NULL) {
        return;
    }
    
    avl_node_traverse_postorder(node->left, callback, user_data);
    avl_node_traverse_postorder(node->right, callback, user_data);
    callback(node->key, node->value, user_data);
}

/* Check if subtree is balanced */
static bool avl_node_is_balanced(avl_node_t* node) {
    if (node == NULL) {
        return true;
    }
    
    int balance = avl_node_balance_factor(node);
    if (balance < -1 || balance > 1) {
        return false;
    }
    
    return avl_node_is_balanced(node->left) && avl_node_is_balanced(node->right);
}

/* Public API functions */

/* Create a new AVL tree */
avl_tree_t* avl_create(void) {
    avl_tree_t* tree = (avl_tree_t*)safe_malloc(sizeof(avl_tree_t));
    tree->root = NULL;
    tree->size = 0;
    tree->rotation_count = 0;
    tree->ll_rotation_count = 0;
    tree->rr_rotation_count = 0;
    tree->lr_rotation_count = 0;
    tree->rl_rotation_count = 0;
    
    LOG_INFO("Created AVL tree");
    return tree;
}

/* Destroy AVL tree and free all memory */
void avl_destroy(avl_tree_t* tree) {
    if (tree == NULL) {
        return;
    }
    
    avl_node_destroy_recursive(tree->root);
    
    LOG_INFO("Destroyed AVL tree (size=%zu, rotations=%zu)", tree->size, tree->rotation_count);
    safe_free(tree);
}

/* Clear all nodes from tree */
void avl_clear(avl_tree_t* tree) {
    if (tree == NULL) {
        return;
    }
    
    avl_node_destroy_recursive(tree->root);
    tree->root = NULL;
    tree->size = 0;
    
    LOG_INFO("Cleared AVL tree");
}

/* Insert a key-value pair */
status_t avl_insert(avl_tree_t* tree, int key, int value) {
    if (tree == NULL) {
        LOG_ERROR("Cannot insert into NULL tree");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    bool inserted = false;
    tree->root = avl_node_insert(tree, tree->root, key, value, &inserted);
    
    if (inserted) {
        tree->size++;
        LOG_DEBUG("Inserted key %d (size=%zu)", key, tree->size);
    }
    
    return STATUS_OK;
}

/* Delete a key */
status_t avl_delete(avl_tree_t* tree, int key) {
    if (tree == NULL) {
        LOG_ERROR("Cannot delete from NULL tree");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    bool deleted = false;
    tree->root = avl_node_delete(tree, tree->root, key, &deleted);
    
    if (deleted) {
        tree->size--;
        LOG_DEBUG("Deleted key %d (size=%zu)", key, tree->size);
        return STATUS_OK;
    }
    
    LOG_DEBUG("Cannot delete: key %d not found", key);
    return STATUS_ERROR_NOT_FOUND;
}

/* Search for a key */
status_t avl_search(avl_tree_t* tree, int key, int* value) {
    if (tree == NULL) {
        LOG_ERROR("Cannot search in NULL tree");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (value == NULL) {
        LOG_ERROR("Output value pointer is NULL");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    avl_node_t* node = avl_node_search(tree->root, key);
    
    if (node != NULL) {
        *value = node->value;
        LOG_DEBUG("Found key %d with value %d", key, *value);
        return STATUS_OK;
    }
    
    LOG_DEBUG("Key %d not found", key);
    return STATUS_ERROR_NOT_FOUND;
}

/* Check if tree contains a key */
bool avl_contains(avl_tree_t* tree, int key) {
    int dummy;
    return avl_search(tree, key, &dummy) == STATUS_OK;
}

/* Traversal operations */
void avl_traverse_inorder(avl_tree_t* tree, avl_traverse_callback_t callback, void* user_data) {
    if (tree != NULL && callback != NULL) {
        avl_node_traverse_inorder(tree->root, callback, user_data);
    }
}

void avl_traverse_preorder(avl_tree_t* tree, avl_traverse_callback_t callback, void* user_data) {
    if (tree != NULL && callback != NULL) {
        avl_node_traverse_preorder(tree->root, callback, user_data);
    }
}

void avl_traverse_postorder(avl_tree_t* tree, avl_traverse_callback_t callback, void* user_data) {
    if (tree != NULL && callback != NULL) {
        avl_node_traverse_postorder(tree->root, callback, user_data);
    }
}

/* Utility functions */
size_t avl_size(avl_tree_t* tree) {
    return (tree != NULL) ? tree->size : 0;
}

int avl_height(avl_tree_t* tree) {
    return (tree != NULL) ? avl_node_height(tree->root) : 0;
}

int avl_min(avl_tree_t* tree) {
    if (tree == NULL || tree->root == NULL) {
        return INT_MIN;
    }
    
    avl_node_t* min_node = avl_node_find_min(tree->root);
    return min_node->key;
}

int avl_max(avl_tree_t* tree) {
    if (tree == NULL || tree->root == NULL) {
        return INT_MAX;
    }
    
    avl_node_t* max_node = avl_node_find_max(tree->root);
    return max_node->key;
}

bool avl_is_balanced(avl_tree_t* tree) {
    if (tree == NULL) {
        return true;
    }
    return avl_node_is_balanced(tree->root);
}

/* Print AVL tree statistics */
void avl_print_stats(avl_tree_t* tree) {
    if (tree == NULL) {
        printf("AVL Tree: NULL\n");
        return;
    }
    
    printf("\n=== AVL Tree Statistics ===\n");
    printf("Size (nodes):        %zu\n", tree->size);
    printf("Height:              %d\n", avl_height(tree));
    printf("Total Rotations:     %zu\n", tree->rotation_count);
    printf("  LL Rotations:      %zu\n", tree->ll_rotation_count);
    printf("  RR Rotations:      %zu\n", tree->rr_rotation_count);
    printf("  LR Rotations:      %zu\n", tree->lr_rotation_count);
    printf("  RL Rotations:      %zu\n", tree->rl_rotation_count);
    printf("Is Balanced:         %s\n", avl_is_balanced(tree) ? "Yes" : "No");
    
    if (tree->size > 0) {
        printf("Min Key:             %d\n", avl_min(tree));
        printf("Max Key:             %d\n", avl_max(tree));
    }
    
    printf("===========================\n\n");
}
