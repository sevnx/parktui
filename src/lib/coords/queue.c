#include "lib/coords/queue.h"
#include "lib/alloc/arena.h"
#include <stdbool.h>
#include <stdlib.h>

void init_queue(Queue* q) {
    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
}

bool position_queue_is_empty(const Queue* q) {
    return q->head == NULL;
}
void enqueue(Arena* arena, Queue* q, Position p) {
    QueueNode* node = arena_alloc(arena, sizeof(QueueNode));
    node->position = p;
    node->next = NULL;

    if (q->tail)
        q->tail->next = node;
    else
        q->head = node;

    q->tail = node;
    q->size++;
}

QueueNode* dequeue(Queue* q) {
    if (position_queue_is_empty(q)) {
        return NULL;
    }

    QueueNode* n = q->head;
    q->head = n->next;
    if (!q->head)
        q->tail = NULL;

    q->size--;
    return n;
}

void destroy_queue(Queue* q) {
    QueueNode* node = q->head;
    while (node) {
        QueueNode* next = node->next;
        free(node);
        node = next;
    }
    q->head = q->tail = NULL;
    q->size = 0;
}
