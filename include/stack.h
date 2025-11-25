#ifndef STACK_H
#define STACK_H

#include "utils.h"
#include <stddef.h>
#include <stdbool.h>

/* Stack node structure */
typedef struct stack_node {
    int value;
    struct stack_node* next;
} stack_node_t;

/* Stack structure (LIFO - Last In First Out) */
typedef struct stack {
    stack_node_t* top;          /* Top of the stack (push/pop here) */
    size_t size;                /* Number of elements in stack */
    size_t push_count;          /* Statistics: total pushes */
    size_t pop_count;           /* Statistics: total pops */
} stack_t;

/* Stack lifecycle functions */
stack_t* stack_create(void);
void stack_destroy(stack_t* stack);
void stack_clear(stack_t* stack);

/* Stack operations */
status_t stack_push(stack_t* stack, int value);
status_t stack_pop(stack_t* stack, int* value);
status_t stack_peek(stack_t* stack, int* value);

/* Stack utility functions */
bool stack_is_empty(stack_t* stack);
size_t stack_size(stack_t* stack);
void stack_print_stats(stack_t* stack);

#endif /* STACK_H */
