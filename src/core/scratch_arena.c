#include "core/scratch_arena.h"

#include <stdio.h>
#include <stdlib.h>

#define SCRATCH_ARENA_CAPACITY (1024 * 1024)

static _Thread_local Arena* scratch_arena = NULL;

Arena* scratch_arena_get(void) {
    if (scratch_arena == NULL) {
        scratch_arena = arena_new(SCRATCH_ARENA_CAPACITY);
        if (scratch_arena == NULL) {
            fprintf(stderr, "Failed to allocate scratch arena\n");
            exit(EXIT_FAILURE);
        }
    }
    return scratch_arena;
}
