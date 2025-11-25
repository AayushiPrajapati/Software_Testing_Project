# Hash Map Design Document

## Overview

This document describes the design and implementation of a **hash table with separate chaining** for collision resolution and **dynamic rehashing** for load factor management.

## Data Structure

### Hash Map Structure

```c
typedef struct hashmap {
    hashmap_entry_t** buckets;   // Array of bucket pointers
    size_t capacity;              // Total number of buckets
    size_t size;                  // Number of key-value pairs
    size_t collision_count;       // Statistics: number of collisions
    size_t rehash_count;          // Statistics: number of rehashes
} hashmap_t;
```

### Entry Structure

```c
typedef struct hashmap_entry {
    int key;
    int value;
    struct hashmap_entry* next;  // For separate chaining
} hashmap_entry_t;
```

## Hash Function

### DJB2 Algorithm

```c
uint32_t hash_int(int key) {
    uint32_t hash = 5381;
    uint8_t* bytes = (uint8_t*)&key;
    
    for (size_t i = 0; i < sizeof(int); i++) {
        hash = ((hash << 5) + hash) + bytes[i]; // hash * 33 + byte
    }
    
    return hash;
}
```

**Properties**:
- Fast computation (shift + addition)
- Good distribution for integers
- Deterministic (same key → same hash)

### Bucket Selection

```c
size_t index = hash_int(key) % capacity;
```

**Trade-off**: Modulo operation introduces bias but ensures valid index

## Collision Resolution: Separate Chaining

### Why Separate Chaining?

**Advantages**:
- Simple implementation
- No clustering issues
- Handles high load factors
- Easy deletion

**Disadvantages**:
- Extra memory for pointers
- Cache-unfriendly (linked list traversal)
- Memory fragmentation

### Insertion Algorithm

```
1. Calculate bucket index: idx = hash(key) % capacity
2. Check if key exists in chain at buckets[idx]
   - If exists: update value
   - If not: prepend new entry to chain
3. Check load factor
   - If > 0.75: trigger rehashing
```

**Time Complexity**:
- Average: O(1 + α) where α = n/m (load factor)
- Worst: O(n) if all keys hash to same bucket

### Deletion Algorithm

```
1. Calculate bucket index
2. Traverse chain to find key
3. Remove entry from chain:
   - If head: buckets[idx] = entry->next
   - If middle/end: prev->next = entry->next
4. Free entry
```

**Time Complexity**: O(1 + α) average

## Dynamic Rehashing

### Trigger Condition

```c
if (hashmap_load_factor(map) >= HASHMAP_LOAD_FACTOR_THRESHOLD) {
    hashmap_rehash(map);
}
```

**Load Factor Threshold**: 0.75
- Below 0.75: Efficient operations, minimal collisions
- Above 0.75: Increased collisions, slower operations

### Rehashing Process

```
1. Allocate new bucket array: new_capacity = old_capacity * 2
2. For each old bucket:
   a. For each entry in chain:
      - Calculate new bucket index
      - Insert into new array
3. Free old bucket array
4. Update capacity
```

**Key Points**:
- All entries are redistributed
- Chains are broken and reformed
- No entries are lost
- Load factor halves (temporarily)

### Rehashing Complexity

**Time**: O(n) where n is number of entries
**Space**: O(m') where m' is new capacity

**Amortized Cost**:
- Rehashing happens log(n) times
- Total cost over n insertions: O(n log n)
- Amortized per insertion: O(log n)
- But in practice close to O(1) due to doubling strategy

## Memory Management

### Allocation Strategy

```
Initial capacity: 16 buckets
Resize factor: 2x
```

**Growth Pattern**: 16 → 32 → 64 → 128 → 256 → ...

**Memory Overhead**:
- Bucket array: capacity * sizeof(void*)
- Entries: size * sizeof(hashmap_entry_t)
- Total: O(m + n)

### Deallocation

```
1. For each bucket:
   a. Traverse chain
   b. Free each entry
2. Free bucket array
3. Free map structure
```

**Critical**: Must free all entries before bucket array to avoid leaks

## Performance Characteristics

### Best Case

- **Load factor**: < 0.5
- **Distribution**: Uniform
- **Insert/Get/Delete**: O(1)

### Average Case

- **Load factor**: 0.5 - 0.75
- **Distribution**: Good hash function
- **Insert/Get/Delete**: O(1 + α) ≈ O(1)

### Worst Case

- **Load factor**: > 0.75
- **Distribution**: All collisions
- **Insert/Get/Delete**: O(n)

### Space Complexity

- **Total**: O(m + n)
- **Per entry**: ~24 bytes (key + value + pointer)
- **Bucket array**: 8 bytes × capacity

## Fuzzing Targets

### 1. Rehashing Race Conditions

**Scenario**: Concurrent operations during rehash
- While rehashing, old bucket array is invalid
- Any reference to old pointers → use-after-free

**Test**: Interleaved insert/delete during high load

### 2. Hash Collision Chains

**Scenario**: Long chains with many collisions
- Insert many keys with same hash
- Chain traversal bugs
- Off-by-one in chain length

**Test**: Insert keys that hash to same bucket

### 3. Memory Leaks in Error Paths

**Scenario**: Allocation fails mid-rehash
- Some entries moved, some not
- Early return without cleanup
- Memory leak

**Test**: Trigger OOM during rehash

### 4. Integer Overflow

**Scenario**: Size calculation overflow
```c
new_capacity = old_capacity * 2;  // Overflow if old_capacity > SIZE_MAX/2
```

**Test**: Insert until capacity approaches SIZE_MAX

### 5. Bucket Index Calculation

**Scenario**: Modulo with zero capacity
```c
index = hash % 0;  // Division by zero
```

**Test**: Operations on uninitialized map

## Optimizations

### Possible Improvements

1. **Cache-friendly storage**: Array-based chaining instead of linked lists
2. **Robin Hood hashing**: Open addressing with variance reduction
3. **Prime capacity**: Reduce clustering with prime-sized tables
4. **Incremental rehashing**: Spread rehash cost over multiple operations
5. **Vectorized search**: SIMD for chain traversal

### Trade-offs

| Optimization | Benefit | Cost |
|-------------|---------|------|
| Prime capacity | Better distribution | Slower modulo |
| Robin Hood | Bounded variance | Complex insertion |
| Incremental rehash | No latency spikes | Additional state |
| Array chaining | Cache-friendly | Fixed chain size |

## Comparison with Alternatives

### vs. Open Addressing

**Open Addressing**:
- Better cache locality
- No pointer overhead
- Clustering issues
- Difficult deletion

**Separate Chaining** (this implementation):
- Simple deletion
- Handles high load factors
- Pointer overhead
- Poor cache locality

### vs. Cuckoo Hashing

**Cuckoo Hashing**:
- O(1) worst-case lookup
- Complex insertion
- Potential infinite loops

**Separate Chaining**:
- O(1) average lookup
- Simple insertion
- O(n) worst-case

## Implementation Notes

### Invariants

1. `size <= capacity * LOAD_FACTOR_THRESHOLD`
2. `capacity` is always power of 2
3. All entries are reachable from bucket array
4. No cycles in chains

### Edge Cases

1. **Empty map**: size=0, operations should not crash
2. **Single entry**: no collisions, direct access
3. **All collisions**: degenerate to linked list
4. **Repeated insert/delete**: handle key reuse

## Conclusion

This hash map implementation prioritizes:
- **Simplicity**: Separate chaining is easy to understand and debug
- **Reliability**: Clear memory management, no hidden states
- **Testability**: Fuzzing targets well-defined rehash and collision logic

The design is intentionally straightforward to serve as a **fuzzing target**, where simplicity helps isolate bugs in core logic rather than complex optimizations.
