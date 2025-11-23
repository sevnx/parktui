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
    void init_queue(T##Queue* q) {                                                                 \
        q->head = NULL;                                                                            \
        q->tail = NULL;                                                                            \
        q->size = 0;                                                                               \
    }                                                                                              \
                                                                                                   \
    bool prefix##_queue_is_empty(const T##Queue* q) {                                              \
        return q->head == NULL;                                                                    \
    }                                                                                              \
    void prefix##_enqueue(Arena* arena, T##Queue* q, T p) {                                        \
        T##QueueNode* node = arena_alloc(arena, sizeof(T##QueueNode));                             \
        node->data = p;                                                                            \
        node->next = NULL;                                                                         \
                                                                                                   \
        if (q->tail)                                                                               \
            q->tail->next = node;                                                                  \
        else                                                                                       \
            q->head = node;                                                                        \
                                                                                                   \
        q->tail = node;                                                                            \
        q->size++;                                                                                 \
    }                                                                                              \
                                                                                                   \
    T##QueueNode* prefix##_dequeue(T##Queue* q) {                                                  \
        if (prefix##_queue_is_empty(q)) {                                                          \
            return NULL;                                                                           \
        }                                                                                          \
                                                                                                   \
        T##QueueNode* n = q->head;                                                                 \
        q->head = n->next;                                                                         \
        if (!q->head)                                                                              \
            q->tail = NULL;                                                                        \
                                                                                                   \
        q->size--;                                                                                 \
        return n;                                                                                  \
    }                                                                                              \
                                                                                                   \
    void prefix##_destroy_queue(T##Queue* q) {                                                     \
        T##QueueNode* node = q->head;                                                              \
        while (node) {                                                                             \
            T##QueueNode* next = node->next;                                                       \
            node = next;                                                                           \
        }                                                                                          \
        q->head = q->tail = NULL;                                                                  \
        q->size = 0;                                                                               \
    }
