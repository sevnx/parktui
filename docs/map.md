# Maps

Every map in the game is stored in the `resources/maps` directory.

## Size

Each map is around 139 tiles wide and 37 tiles high.

## Structure

Each map follows the same structure:

The file begin with the width and height of the map

Each cell of the map use one of the following symbol:

- W = wall
- S = parking slot
- X = parking slot indicator (should be placed next to a parking slot)
- I = entry
- O = exit
- B = barrier
- T = ticket machine (used for both entry and exit; should be placed next to each one)
- ← = road going left
- ↑ = road going up
- → = road going right
- ↓ = road going down
- ↖ = road going both up and left
- ↗ = road going both up and right
- ↘ = road going both down and right
- ↙ = road going both down and left
- F = decoration (flower)
- `SPACE` = decoration (empty space)
