#include "queue.h"
#include <stdio.h>
#include <stdlib.h>

/* Create a new queue node */
static queue_node_t* queue_node_create(int value) {
    queue_node_t* node = (queue_node_t*)safe_malloc(sizeof(queue_node_t));
    node->value = value;
    node->next = NULL;
    return node;
}

/* Free a queue node */
static void queue_node_destroy(queue_node_t* node) {
    safe_free(node);
}

/* Create a new queue */
queue_t* queue_create(void) {
    queue_t* queue = (queue_t*)safe_malloc(sizeof(queue_t));
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
    queue->enqueue_count = 0;
    queue->dequeue_count = 0;
    
    LOG_INFO("Created queue");
    return queue;
}

/* Destroy queue and free all memory */
void queue_destroy(queue_t* queue) {
    if (queue == NULL) {
        return;
    }
    
    /* Free all nodes */
    queue_node_t* current = queue->front;
    while (current != NULL) {
        queue_node_t* next = current->next;
        queue_node_destroy(current);
        current = next;
    }
    
    LOG_INFO("Destroyed queue (size=%zu, enqueues=%zu, dequeues=%zu)", 
             queue->size, queue->enqueue_count, queue->dequeue_count);
    
    safe_free(queue);
}

/* Clear all elements from queue */
void queue_clear(queue_t* queue) {
    if (queue == NULL) {
        return;
    }
    
    queue_node_t* current = queue->front;
    while (current != NULL) {
        queue_node_t* next = current->next;
        queue_node_destroy(current);
        current = next;
    }
    
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
    
    LOG_INFO("Cleared queue");
}

/* Enqueue (add to rear) */
status_t queue_enqueue(queue_t* queue, int value) {
    if (queue == NULL) {
        LOG_ERROR("Cannot enqueue to NULL queue");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    queue_node_t* new_node = queue_node_create(value);
    
    if (queue->rear == NULL) {
        /* Queue is empty */
        queue->front = new_node;
        queue->rear = new_node;
    } else {
        /* Add to rear */
        queue->rear->next = new_node;
        queue->rear = new_node;
    }
    
    queue->size++;
    queue->enqueue_count++;
    
    LOG_DEBUG("Enqueued value %d (size=%zu)", value, queue->size);
    return STATUS_OK;
}

/* Dequeue (remove from front) */
status_t queue_dequeue(queue_t* queue, int* value) {
    if (queue == NULL) {
        LOG_ERROR("Cannot dequeue from NULL queue");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (value == NULL) {
        LOG_ERROR("Output value pointer is NULL");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (queue->front == NULL) {
        LOG_DEBUG("Cannot dequeue from empty queue");
        return STATUS_ERROR_EMPTY;
    }
    
    queue_node_t* front_node = queue->front;
    *value = front_node->value;
    
    queue->front = front_node->next;
    
    /* If queue becomes empty, update rear */
    if (queue->front == NULL) {
        queue->rear = NULL;
    }
    
    queue_node_destroy(front_node);
    queue->size--;
    queue->dequeue_count++;
    
    LOG_DEBUG("Dequeued value %d (size=%zu)", *value, queue->size);
    return STATUS_OK;
}

/* Peek (view front without removing) */
status_t queue_peek(queue_t* queue, int* value) {
    if (queue == NULL) {
        LOG_ERROR("Cannot peek NULL queue");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (value == NULL) {
        LOG_ERROR("Output value pointer is NULL");
        return STATUS_ERROR_NULL_POINTER;
    }
    
    if (queue->front == NULL) {
        LOG_DEBUG("Cannot peek empty queue");
        return STATUS_ERROR_EMPTY;
    }
    
    *value = queue->front->value;
    LOG_DEBUG("Peeked value %d", *value);
    return STATUS_OK;
}

/* Check if queue is empty */
bool queue_is_empty(queue_t* queue) {
    return (queue == NULL || queue->front == NULL);
}

/* Get queue size */
size_t queue_size(queue_t* queue) {
    return (queue != NULL) ? queue->size : 0;
}

/* Print queue statistics */
void queue_print_stats(queue_t* queue) {
    if (queue == NULL) {
        printf("Queue: NULL\n");
        return;
    }
    
    printf("\n=== Queue Statistics ===\n");
    printf("Size:            %zu\n", queue->size);
    printf("Total Enqueues:  %zu\n", queue->enqueue_count);
    printf("Total Dequeues:  %zu\n", queue->dequeue_count);
    printf("Is Empty:        %s\n", queue_is_empty(queue) ? "Yes" : "No");
    printf("========================\n\n");
}
