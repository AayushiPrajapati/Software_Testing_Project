#ifndef QUEUE_H
#define QUEUE_H

#include "utils.h"
#include <stddef.h>
#include <stdbool.h>

/* Queue node structure */
typedef struct queue_node {
    int value;
    struct queue_node* next;
} queue_node_t;

/* Queue structure (FIFO - First In First Out) */
typedef struct queue {
    queue_node_t* front;        /* Front of the queue (dequeue from here) */
    queue_node_t* rear;         /* Rear of the queue (enqueue here) */
    size_t size;                /* Number of elements in queue */
    size_t enqueue_count;       /* Statistics: total enqueues */
    size_t dequeue_count;       /* Statistics: total dequeues */
} queue_t;

/* Queue lifecycle functions */
queue_t* queue_create(void);
void queue_destroy(queue_t* queue);
void queue_clear(queue_t* queue);

/* Queue operations */
status_t queue_enqueue(queue_t* queue, int value);
status_t queue_dequeue(queue_t* queue, int* value);
status_t queue_peek(queue_t* queue, int* value);

/* Queue utility functions */
bool queue_is_empty(queue_t* queue);
size_t queue_size(queue_t* queue);
void queue_print_stats(queue_t* queue);

#endif /* QUEUE_H */
