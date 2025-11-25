# AVL Tree Design Document

## Overview

This document describes the implementation of an **AVL tree** (Adelson-Velsky and Landis tree), a self-balancing binary search tree that maintains O(log n) height through automatic rotations.

## Data Structure

### Tree Structure

```c
typedef struct avl_tree {
    avl_node_t* root;            // Root node
    size_t size;                 // Number of nodes
    size_t rotation_count;       // Total rotations performed
    size_t ll_rotation_count;    // Left-Left rotations
    size_t rr_rotation_count;    // Right-Right rotations
    size_t lr_rotation_count;    // Left-Right rotations
    size_t rl_rotation_count;    // Right-Left rotations
} avl_tree_t;
```

### Node Structure

```c
typedef struct avl_node {
    int key;
    int value;
   int height;                  // Height for balance calculation
    struct avl_node* left;
    struct avl_node* right;
} avl_node_t;
```

## Balance Property

### Balance Factor

```c
balance_factor(node) = height(left_child) - height(right_child)
```

**AVL invariant**: For every node, `-1 ≤ balance_factor ≤ 1`

**Violation triggers rebalancing**:
- `balance_factor > 1`: Left-heavy (LL or LR case)
- `balance_factor < -1`: Right-heavy (RR or RL case)

## Rotation Operations

### Single Rotations

#### Right Rotation (LL Case)

**When**: Left-left imbalance (balance_factor > 1, left child balance_factor ≥ 0)

```
       y                x
      / \              / \
     x   C    =>      A   y
    / \                  / \
   A   B                B   C

Height: h+2          Height: h+1
```

**Code**:
```c
avl_node_t* avl_rotate_right(avl_node_t* y) {
    avl_node_t* x = y->left;
    avl_node_t* B = x->right;
    
    x->right = y;
    y->left = B;
    
    update_height(y);
    update_height(x);
    
    return x;  // New root
}
```

#### Left Rotation (RR Case)

**When**: Right-right imbalance (balance_factor < -1, right child balance_factor ≤ 0)

```
     x                y
    / \              / \
   A   y      =>    x   C
      / \          / \
     B   C        A   B

Height: h+2        Height: h+1
```

### Double Rotations

#### Left-Right Rotation (LR Case)

**When**: Left-right imbalance (balance_factor > 1, left child balance_factor < 0)

```
       z                z                y
      / \              / \              / \
     x   D            y   D            x   z
    / \       =>     / \       =>     / \ / \
   A   y            x   C            A  B C  D
      / \          / \
     B   C        A   B

Step 1: Left on x     Step 2: Right on z
```

**Code**:
```c
node->left = avl_rotate_left(node->left);   // LR step 1
return avl_rotate_right(node);               // LR step 2
```

#### Right-Left Rotation (RL Case)

**When**: Right-left imbalance (balance_factor < -1, right child balance_factor > 0)

```
     x                x                y
    / \              / \              / \
   A   z            A   y            x   z
      / \      =>      / \      =>  / \ / \
     y   D            B   z        A  B C  D
    / \                  / \
   B   C                C   D

Step 1: Right on z     Step 2: Left on x
```

## Insertion Algorithm

### High-Level Process

```
1. Recursive BST insertion
2. Update heights on recursion unwind
3. Calculate balance factor
4. Rebalance if needed (4 rotation cases)
5. Return new subtree root
```

### Detailed Algorithm

```c
avl_node_t* avl_insert(node, key, value):
    // Base case: create new node
    if node == NULL:
        return create_node(key, value)
    
    // Recursive insertion
    if key < node->key:
        node->left = avl_insert(node->left, key, value)
    else if key > node->key:
        node->right = avl_insert(node->right, key, value)
    else:
        node->value = value  // Update existing
        return node
    
    // Update height
    node->height = 1 + max(height(left), height(right))
    
    // Get balance factor
    balance = height(left) - height(right)
    
    // Rebalance (4 cases)
    if balance > 1 and key < node->left->key:
        return rotate_right(node)  // LL
    if balance < -1 and key > node->right->key:
        return rotate_left(node)   // RR
    if balance > 1 and key > node->left->key:
        node->left = rotate_left(node->left)
        return rotate_right(node)  // LR
    if balance < -1 and key < node->right->key:
        node->right = rotate_right(node->right)
        return rotate_left(node)   // RL
    
    return node
```

**Time Complexity**: O(log n)
- Search path: O(log n)
- Rotations: O(1) per rotation, at most 2
- Height updates: O(log n) on path

## Deletion Algorithm

### Cases

1. **Leaf node**: Simply remove
2. **One child**: Replace with child
3. **Two children**: Replace with in-order successor

### Detailed Algorithm

```c
avl_node_t* avl_delete(node, key):
    if node == NULL:
        return NULL
    
    // Recursive search
    if key < node->key:
        node->left = avl_delete(node->left, key)
    else if key > node->key:
        node->right = avl_delete(node->right, key)
    else:
        // Node to delete found
        if node->left == NULL:
            temp = node->right
            free(node)
            return temp
        else if node->right == NULL:
            temp = node->left
            free(node)
            return temp
        
        // Two children: get successor
        successor = find_min(node->right)
        node->key = successor->key
        node->value = successor->value
        node->right = avl_delete(node->right, successor->key)
    
    // Update height and rebalance
    node->height = 1 + max(height(left), height(right))
    balance = height(left) - height(right)
    
    // Same 4 rotation cases as insertion
    [... rebalancing logic ...]
    
    return node
```

**Time Complexity**: O(log n)

## Height Guarantees

### Maximum Height

For AVL tree with n nodes:

```
h ≤ 1.44 * log₂(n + 2) - 0.328
```

**Proof sketch**:
- Minimum nodes for height h: N(h) = N(h-1) + N(h-2) + 1 (Fibonacci-like)
- N(h) ≈ φʰ where φ = (1 + √5)/2 (golden ratio)
- h ≈ 1.44 * log₂(n)

### Comparison

| Tree Type | Max Height |
|-----------|-----------|
| Unbalanced BST | O(n) |
| AVL Tree | 1.44 log n |
| Red-Black Tree | 2 log n |
| Perfect BST | log n |

**AVL is tightest balanced**: Closest to perfect tree

## Performance Characteristics

### Time Complexity

| Operation | Average | Worst |
|-----------|---------|-------|
| Search | O(log n) | O(log n) |
| Insert | O(log n) | O(log n) |
| Delete | O(log n) | O(log n) |
| Min/Max | O(log n) | O(log n) |

### Space Complexity

- **Per node**: 24 bytes (key + value + height + 2 pointers)
- **Total**: O(n)
- **Overhead**: 1 int for height (vs. BST)

### Rotation Statistics

**Average number of rotations**:
- Insert: 0.5 rotations per operation
- Delete: 0.21 rotations per operation

**Worst case**:
- Insert: 1 rotation (or 1 double rotation)
- Delete: O(log n) rotations (cascade up)

## Memory Management

### Node Lifecycle

```
1. Allocation: safe_malloc in create_node()
2. Linking: Update parent/child pointers
3. Rotation: Change pointers (nodes stay allocated)
4. Deletion: Recursive post-order free
```

### Critical Memory Paths

1. **Rotation**: Only pointers change, no allocation
2. **Insertion**: One allocation per new node
3. **Deletion**: One deallocation per removed node
4. **Tree destruction**: Recursive deallocation

## Fuzzing Targets

### 1. Rotation Pointer Corruption

**Scenario**: Incorrect pointer updates during rotation

```
// Before rotation
     y
    / \
   x   C

// Incorrect rotation (forgot to update y->left)
     x
    / \
   A   y   <- y->left still points to x (cycle!)
      / \
     B   C
```

**Test**: Sequence that triggers all 4 rotations

### 2. Height Update Bugs

**Scenario**: Height not updated after rotation

```
// After rotation, heights should be:
// y->height = 1 + max(height(B), height(C))
// x->height = 1 + max(height(A), height(y))

// If forgotten:
// balance_factor will be wrong
// Further rotations will fail
```

**Test**: Deep trees with cascading rotations

### 3. Successor Deletion Bug

**Scenario**: Delete node with two children

```
1. Find successor (min in right subtree)
2. Copy successor data to deleted node
3. Recursively delete successor
4. If step 3 fails, we have dangling successor pointer
```

**Test**: Delete non-leaf nodes repeatedly

### 4. Memory Leaks in Rotation

**Scenario**: Rotation partially completes, then errors

```
1. Start rotation
2. Allocate temporary node
3. Error occurs (OOM)
4. Early return without cleanup
```

**Test**: Inject allocation failures

### 5. Balance Factor Calculation

**Scenario**: Off-by-one in height calculation

```c
// Wrong:
height = max(left, right)  // Missing +1

// Correct:
height = 1 + max(left, right)
```

**Test**: Verify all rotations maintain -1 ≤ BF ≤ 1

## Comparison with Alternatives

### vs. Red-Black Tree

| Feature | AVL | Red-Black |
|---------|-----|-----------|
| Height | 1.44 log n | 2 log n |
| Lookup | Faster (shorter) | Slower (taller) |
| Insert | More rotations | Fewer rotations |
| Delete | More rotations | Fewer rotations |
| Use case | Read-heavy | Write-heavy |

### vs. B-Tree

| Feature | AVL | B-Tree |
|---------|-----|--------|
| Node degree | 2 | B |
| Height | log₂ n | log_B n |
| Cache | Poor | Excellent |
| Use case | In-memory | Disk-based |

## Implementation Notes

### Invariants

1. BST property: left < root < right
2. Balance factor: -1 ≤ BF ≤ 1 for all nodes
3. Height: node->height = 1 + max(left, right)
4. No cycles in tree

### Edge Cases

1. **Empty tree**: root = NULL
2. **Single node**: No rotations possible
3. **Linear insert (1,2,3,...)**: Triggers RR rotations  
4. **Reverse linear (3,2,1,...)**: Triggers LL rotations
5. **Zig-zag (1,3,2)**: Triggers RL rotation

## Rotation Pattern Examples

### Trigger LL Rotation

```c
Insert: 3, 2, 1
Result: Tree rotates right at 3

    3         2
   /         / \
  2    =>   1   3
 /
1
```

### Trigger LR Rotation

```c
Insert: 3, 1, 2
Result: Left rotation at 1, then right at 3

  3         3         2
 /         /         / \
1    =>   2    =>   1   3
 \       /
  2     1
```

## Conclusion

AVL trees provide:
- **Guaranteed O(log n)** operations
- **Tightest height balance** among BSTs
- **Complex rotation logic** ideal for fuzzing

The implementation focuses on:
- **Correctness**: All 4 rotation cases handled
- **Statistics**: Track rotation frequency for analysis
- **Testability**: Clear separation of concerns

Perfect fuzzing target because rotations involve:
- Multiple pointer updates
- Recursive height propagation
- Different code paths (4 rotation types)
- State dependencies (balance factors)
