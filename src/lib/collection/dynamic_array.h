#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include "lib/alloc/arena.h"
#include <stdbool.h>
#include <stddef.h>

#define DYNAMIC_ARRAY_GROWTH_FACTOR 2
#define DYNAMIC_ARRAY_INITIAL_CAPACITY 1

#define DYNAMIC_ARRAY_DEFINE(T)                                                                    \
    typedef struct {                                                                               \
        T* items;                                                                                  \
        size_t size;                                                                               \
        size_t capacity;                                                                           \
    } T##Array

#define DYNAMIC_ARRAY_INIT(array)                                                                  \
    do {                                                                                           \
        (array).items = NULL;                                                                      \
        (array).size = 0;                                                                          \
        (array).capacity = 0;                                                                      \
    } while (0)

#define DYNAMIC_ARRAY_PUSH(arena, array, item)                                                     \
    do {                                                                                           \
        if ((array).size >= (array).capacity) {                                                    \
            size_t new_capacity = (array).capacity == 0                                            \
                                    ? DYNAMIC_ARRAY_INITIAL_CAPACITY                               \
                                    : (array).capacity * DYNAMIC_ARRAY_GROWTH_FACTOR;              \
            (array).items = arena_realloc((arena),                                                 \
                                          (array).items,                                           \
                                          (array).capacity * sizeof(*(array).items),               \
                                          new_capacity * sizeof(*(array).items));                  \
            (array).capacity = new_capacity;                                                       \
        }                                                                                          \
        (array).items[(array).size++] = (item);                                                    \
    } while (0)

#define DYNAMIC_ARRAY_GET(array, index) ((array).items[index])

// This is a GNU C only extension, which is fine for this project
#define DYNAMIC_ARRAY_CONTAINS(array, item, comparator)                                            \
    ({                                                                                             \
        bool found = false;                                                                        \
        for (size_t _i = 0; _i < (array).size; _i++) {                                             \
            if ((comparator)((array).items[_i], (item))) {                                         \
                found = true;                                                                      \
                break;                                                                             \
            }                                                                                      \
        }                                                                                          \
        found;                                                                                     \
    })

#define DYNAMIC_ARRAY_COUNT(array) ((array).size)

/* Reset size to 0, memory stays allocated in arena */
#define DYNAMIC_ARRAY_CLEAR(array) ((array).size = 0)

#endif /* DYNAMIC_ARRAY_H */
