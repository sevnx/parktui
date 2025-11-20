#ifndef DA_H
#define DA_H

#include "lib/alloc/arena.h"
#include <stddef.h>

#define DA_GROWTH_FACTOR 2
#define DA_INITIAL_CAPACITY 8

#define DA_DEFINE(T)                                                                               \
    typedef struct {                                                                               \
        T* items;                                                                                  \
        size_t size;                                                                               \
        size_t capacity;                                                                           \
    } T##Array

#define DA_INIT(array)                                                                             \
    do {                                                                                           \
        (array).items = NULL;                                                                      \
        (array).size = 0;                                                                          \
        (array).capacity = 0;                                                                      \
    } while (0)

#define DA_PUSH(arena, array, item)                                                                \
    do {                                                                                           \
        if ((array).size >= (array).capacity) {                                                    \
            size_t new_capacity =                                                                  \
              (array).capacity == 0 ? DA_INITIAL_CAPACITY : (array).capacity * DA_GROWTH_FACTOR;   \
            (array).items = arena_realloc((arena),                                                 \
                                          (array).items,                                           \
                                          (array).capacity * sizeof(*(array).items),               \
                                          new_capacity * sizeof(*(array).items));                  \
            (array).capacity = new_capacity;                                                       \
        }                                                                                          \
        (array).items[(array).size++] = (item);                                                    \
    } while (0)

#define DA_GET(array, index) ((array).items[index])

#define DA_COUNT(array) ((array).size)

/* Reset size to 0, memory stays allocated in arena */
#define DA_CLEAR(array) ((array).size = 0)

#endif /* DA_H */
