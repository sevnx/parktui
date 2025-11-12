#include "core/scratch_arena.h"

#include <stdio.h>
#include <stdlib.h>

#define SCRATCH_ARENA_CAPACITY (1024 * 1024)

static _Thread_local Arena* scratch_arena = NULL;

void scratch_arena_free(void) {
    if (scratch_arena != NULL) {
        arena_free(scratch_arena);
        scratch_arena = NULL;
    }
}

Arena* scratch_arena_get(void) {
    if (scratch_arena == NULL) {
        scratch_arena = arena_new(SCRATCH_ARENA_CAPACITY);
        if (scratch_arena == NULL) {
            fprintf(stderr, "Failed to allocate scratch arena\n");
            exit(EXIT_FAILURE);
        }

        atexit(scratch_arena_free);
    }
    return scratch_arena;
}
