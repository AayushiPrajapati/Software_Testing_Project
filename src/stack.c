#include "stack.h"
#include <stdio.h>
#include <stdlib.h>

/* Create a new stack node */
static stack_node_t* stack_node_create(int value) {
    stack_node_t* node = (stack_node_t*)safe_malloc(sizeof(stack_node_t));
    node->value = value;
    node->next = NULL;
    return node;
}

/* Free a stack node */
static void stack_node_destroy(stack_node_t* node) {
    safe_free(node);
}

/* Create a new stack */
stack_t* stack_create(void) {
    stack_t* stack = (stack_t*)safe_malloc(sizeof(stack_t));
    stack->top = NULL;
    stack->size = 0;
    stack->push_count = 0;
    stack->pop_count = 0;
    
    LOG_INFO("Created stack");
    return stack;
}

/* Destroy stack and free all memory */
void stack_destroy(stack_t* stack) {
    if (stack == NULL) {
        return;
    }
    
    /* Free all nodes */
    stack_node_t* current = stack->top;
    while (current != NULL) {
        stack_node_t* next = current->next;
        stack_node_destroy(current);
        current = next;
    }
    
    LOG_INFO("Destroyed stack (size=%zu, pushes=%zu, pops=%zu)", 
             stack->size, stack->push_count, stack->pop_count);
    
    safe_free(stack);
}

/* Clear all elements from stack */
void stack_clear(stack_t* stack) {
    if (stack == NULL) {
        return;
    }
    
    stack_node_t* current = stack->top;
    while (current != NULL) {
        stack_node_t* next = current->next;
        stack_node_destroy(current);
        current = next;
    }
    
    stack->top = NULL;
    stack->size = 0;
    
    LOG_INFO("Cleared stack");
}

/* Push (add to top) */
status_t stack_push(stack_t* stack, int value) {
    if (stack == NULL) {
        LOG_ERROR("Cannot push to NULL stack");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    stack_node_t* new_node = stack_node_create(value);
    
    /* Add to top */
    new_node->next = stack->top;
    stack->top = new_node;
    
    stack->size++;
    stack->push_count++;
    
    LOG_DEBUG("Pushed value %d (size=%zu)", value, stack->size);
    return STATUS_OK;
}

/* Pop (remove from top) */
status_t stack_pop(stack_t* stack, int* value) {
    if (stack == NULL) {
        LOG_ERROR("Cannot pop from NULL stack");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (value == NULL) {
        LOG_ERROR("Output value pointer is NULL");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (stack->top == NULL) {
        LOG_DEBUG("Cannot pop from empty stack");
        return STATUS_ERROR_EMPTY;
    }
    
    stack_node_t* top_node = stack->top;
    *value = top_node->value;
    
    stack->top = top_node->next;
    
    stack_node_destroy(top_node);
    stack->size--;
    stack->pop_count++;
    
    LOG_DEBUG("Popped value %d (size=%zu)", *value, stack->size);
    return STATUS_OK;
}

/* Peek (view top without removing) */
status_t stack_peek(stack_t* stack, int* value) {
    if (stack == NULL) {
        LOG_ERROR("Cannot peek NULL stack");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (value == NULL) {
        LOG_ERROR("Output value pointer is NULL");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (stack->top == NULL) {
        LOG_DEBUG("Cannot peek empty stack");
        return STATUS_ERROR_EMPTY;
    }
    
    *value = stack->top->value;
    LOG_DEBUG("Peeked value %d", *value);
    return STATUS_OK;
}

/* Check if stack is empty */
bool stack_is_empty(stack_t* stack) {
    return (stack == NULL || stack->top == NULL);
}

/* Get stack size */
size_t stack_size(stack_t* stack) {
    return (stack != NULL) ? stack->size : 0;
}

/* Print stack statistics */
void stack_print_stats(stack_t* stack) {
    if (stack == NULL) {
        printf("Stack: NULL\n");
        return;
    }
    
    printf("\n=== Stack Statistics ===\n");
    printf("Size:         %zu\n", stack->size);
    printf("Total Pushes: %zu\n", stack->push_count);
    printf("Total Pops:   %zu\n", stack->pop_count);
    printf("Is Empty:     %s\n", stack_is_empty(stack) ? "Yes" : "No");
    printf("=======================\n\n");
}
