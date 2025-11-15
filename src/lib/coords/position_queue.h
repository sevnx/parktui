
#include "lib/coords/position.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct PositionNode {
    Position position;
    struct PositionNode* next;
} PositionNode;

typedef struct {
    PositionNode* head;
    PositionNode* tail;
    uint16_t size;
} PositionQueue;

void init_queue(PositionQueue* q);
bool position_queue_is_empty(const PositionQueue* q);
void enqueue(PositionQueue* q, Position p);
PositionNode* dequeue(PositionQueue* q);
void destroy_queue(PositionQueue* q);
