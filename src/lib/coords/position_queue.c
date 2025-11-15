// TODO: Use arena
#include "lib/coords/position_queue.h"
#include <stdbool.h>
#include <stdlib.h>

void init_queue(PositionQueue* q) {
    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
}

bool position_queue_is_empty(const PositionQueue* q) {
    return q->head == NULL;
}
void enqueue(PositionQueue* q, Position p) {
    PositionNode* node = malloc(sizeof(PositionNode));
    node->position = p;
    node->next = NULL;

    if (q->tail)
        q->tail->next = node;
    else
        q->head = node;

    q->tail = node;
    q->size++;
}

PositionNode* dequeue(PositionQueue* q) {
    if (position_queue_is_empty(q)) {
        return NULL;
    }

    PositionNode* n = q->head;
    q->head = n->next;
    if (!q->head)
        q->tail = NULL;

    q->size--;
    return n;
}

void destroy_queue(PositionQueue* q) {
    PositionNode* node = q->head;
    while (node) {
        PositionNode* next = node->next;
        free(node);
        node = next;
    }
    q->head = q->tail = NULL;
    q->size = 0;
}
