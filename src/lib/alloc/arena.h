#pragma once

#include <stddef.h>
#include <stdint.h>

typedef size_t ArenaSnapshotSize;

typedef struct Arena {
    uint8_t* data;
    size_t size;
    size_t capacity;
#ifdef DEBUG
    size_t num_allocations;
    size_t num_reallocations;
    size_t num_clears;
    size_t num_restores;
    size_t highest_size;
#endif
} Arena;

/**
 * Creates and allocates a new arena with a fixed capacity.
 * @return A pointer to the new arena or NULL if the allocation failed
 */
Arena* arena_new(size_t capacity);
/**
 * Frees the arena and deallocates the memory.
 */
void arena_free(Arena* arena);

/**
 * Clears the arena, resetting the size to 0.
 */
void arena_clear(Arena* arena);

/**
 * Allocates memory from the arena and returns a pointer to it.
 */
void* arena_alloc(Arena* arena, size_t size);

/**
 * Reallocates memory from the arena. If the pointer is the last allocation,
 * it will be resized in place. Otherwise, a new allocation is made and the
 * data is copied.
 *
 * Does not support shrinking
 */
void* arena_realloc(Arena* arena, void* ptr, size_t old_size, size_t new_size);

/**
 * Takes a snapshot of the arena, returning the current size.
 */
ArenaSnapshotSize arena_snapshot(const Arena* arena);

/**
 * Restores an arena to a previous snapshot.
 */
void arena_restore(Arena* arena, ArenaSnapshotSize snapshot);
