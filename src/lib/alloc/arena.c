#include "arena.h"
#include "lib/error/exit.h"
#include "lib/logger/logger.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

Arena* arena_new(size_t capacity) {
    LOG_TRACE("ARENA - MALLOC - %zu", sizeof(Arena) + sizeof(uint8_t) * capacity);
    size_t size = sizeof(Arena) + sizeof(uint8_t) * capacity;
    Arena* arena = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arena == MAP_FAILED) {
        EXIT_WITH_MESSAGE("Failed to allocate arena");
    }
    arena->data = (uint8_t*)arena + sizeof(Arena);
    arena->size = 0;
    arena->capacity = capacity;
    return arena;
}

void arena_free(Arena* arena) {
    if (arena == NULL) {
        return;
    }
    size_t size = sizeof(Arena) + sizeof(uint8_t) * arena->capacity;
    LOG_TRACE("ARENA - FREE - %zu", size);
    int result = munmap(arena, size);
    if (result != 0) {
        EXIT_WITH_MESSAGE("Failed to free arena");
    }
}

void arena_clear(Arena* arena) {
    LOG_TRACE("ARENA - CLEAR | CURRENT SIZE %zu | CAPACITY %zu", arena->size, arena->capacity);

    arena->size = 0;
}

void* arena_alloc(Arena* arena, size_t size) {
    if (size == 0) {
        return NULL;
    }

    if (arena->size + size > arena->capacity) {
        return NULL;
    }

    LOG_TRACE(
      "ARENA - ALLOC | SIZE %zu | TOTAL %zu | CAPACITY %zu", size, arena->size, arena->capacity);

    void* ptr = arena->data + arena->size;
    arena->size += size;
    return ptr;
}

void* arena_realloc(Arena* arena, void* ptr, size_t old_size, size_t new_size) {
    if (old_size > new_size) {
        EXIT_WITH_MESSAGE("Old size is greater than new size");
    }

    // If the pointer is the last allocation, we can resize in place.
    if (ptr == arena->data + arena->size - old_size) {
        arena->size += new_size - old_size;
        if (arena->size > arena->capacity) {
            return NULL;
        }
        return ptr;
    }

    void* new_ptr = arena_alloc(arena, new_size);
    if (new_ptr == NULL) {
        return NULL;
    }
    memcpy(new_ptr, ptr, old_size);
    return new_ptr;
}

ArenaSnapshotSize arena_snapshot(const Arena* arena) {
    LOG_TRACE("ARENA - SNAPSHOT | CURRENT SIZE %zu", arena->size);
    return arena->size;
}

void arena_restore(Arena* arena, ArenaSnapshotSize snapshot) {
    LOG_TRACE("ARENA - RESTORE | CURRENT SIZE %zu | SNAPSHOT SIZE %zu", arena->size, snapshot);
    if (snapshot > arena->capacity) {
        EXIT_WITH_MESSAGE("Snapshot size is greater than arena capacity");
    }
    arena->size = snapshot;
}
