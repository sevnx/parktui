# Memory Management

The memory management system of the game is based on areans.

Arenas are heap-allocated memory blocks that represent a single lifetime of a part of the program.

Currently we have two arenas:

- `ui_arena`: This arena is used to allocate memory for the UI components.
- `game_arena`: This arena is used to allocate memory for the game logic.

## Snapshots

Arena snapshots allow to capture the current state of the arena and then restore it to that state.
This is useful for temporary allocations.
