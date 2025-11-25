#include "lib/alloc/arena.h"
#include <stdbool.h>
#include <stdint.h>

#define DEFINE_QUEUE(T, prefix)                                                                    \
                                                                                                   \
    typedef struct T##QueueNode {                                                                  \
        T data;                                                                                    \
        struct T##QueueNode* next;                                                                 \
    } T##QueueNode;                                                                                \
                                                                                                   \
    typedef struct {                                                                               \
        T##QueueNode* head;                                                                        \
        T##QueueNode* tail;                                                                        \
        uint16_t size;                                                                             \
    } T##Queue;                                                                                    \
                                                                                                   \
    void prefix##_init_queue(T##Queue* queue) {                                                    \
        queue->head = NULL;                                                                        \
        queue->tail = NULL;                                                                        \
        queue->size = 0;                                                                           \
    }                                                                                              \
                                                                                                   \
    bool prefix##_queue_is_empty(const T##Queue* queue) {                                          \
        return queue->head == NULL;                                                                \
    }                                                                                              \
                                                                                                   \
    void prefix##_enqueue(Arena* arena, T##Queue* queue, T data) {                                 \
        T##QueueNode* node = arena_alloc(arena, sizeof(T##QueueNode));                             \
        node->data = data;                                                                         \
        node->next = NULL;                                                                         \
                                                                                                   \
        if (queue->tail)                                                                           \
            queue->tail->next = node;                                                              \
        else                                                                                       \
            queue->head = node;                                                                    \
                                                                                                   \
        queue->tail = node;                                                                        \
        queue->size++;                                                                             \
    }                                                                                              \
                                                                                                   \
    T prefix##_dequeue(T##Queue* queue) {                                                          \
        assert(!prefix##_queue_is_empty(queue));                                                   \
                                                                                                   \
        T##QueueNode* n = queue->head;                                                             \
        queue->head = n->next;                                                                     \
        if (!queue->head)                                                                          \
            queue->tail = NULL;                                                                    \
                                                                                                   \
        queue->size--;                                                                             \
        return n->data;                                                                            \
    }                                                                                              \
                                                                                                   \
    void prefix##_destroy_queue(T##Queue* queue) {                                                 \
        T##QueueNode* node = queue->head;                                                          \
        while (node) {                                                                             \
            T##QueueNode* next = node->next;                                                       \
            node = next;                                                                           \
        }                                                                                          \
        queue->head = queue->tail = NULL;                                                          \
        queue->size = 0;                                                                           \
    }
