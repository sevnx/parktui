#include "lib/alloc/arena.h"
#include "lib/coords/position.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct QueueNode {
    Position position;
    struct QueueNode* next;
} QueueNode;

typedef struct {
    QueueNode* head;
    QueueNode* tail;
    uint16_t size;
} Queue;

void init_queue(Queue* q);
bool position_queue_is_empty(const Queue* q);
void enqueue(Arena* arena, Queue* q, Position p);
QueueNode* dequeue(Queue* q);
void destroy_queue(Queue* q);
