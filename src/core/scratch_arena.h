#pragma once

#include "lib/alloc/arena.h"

/** Gets or creates a thread-local scratch arena. */
Arena* scratch_arena_get(void);
