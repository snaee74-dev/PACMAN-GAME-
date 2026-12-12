# Pac-Man Fighting Game (C + SDL2)

A kid-friendly maze game in C where the player collects milk, earns chicken rewards and fights 3 ghosts that chase using Dijkstra's algorithm.

## Controls
```
Arrow Keys   Move
Space        Attack the ghost in front
Esc          Exit
```

## How to Run
```
gcc main.c -o pacman -lmingw32 -lSDL2main -lSDL2 -lSDL2_image
./pacman
```
SDL2, SDL2_image and the `images/` folder are required.

## Gameplay
- Collect all milk bottles to win.
- A chicken appears after every 5 milk.
- Each ghost has 3 HP.
- The player has 3 lives, with 1.5 seconds of protection after a hit.

## Score Rule

| Action | Points |
|---|---|
| Milk | +10 |
| Chicken | +50 |
| Ghost defeated | +100 |

## Ghost Speed

| Score | Ghost 1 | Ghost 2 | Ghost 3 |
|---|---|---|---|
| 0 | 380 ms | 420 ms | 460 ms |
| 100 | 320 ms | 360 ms | 400 ms |
| 200 | 260 ms | 300 ms | 340 ms |
| 400 | 150 ms | 180 ms | 220 ms |

**Notes:**
- A lower delay means a faster ghost.
- Ghosts speed up every 50 points, with a minimum delay of 150 ms.
- The maze is stored as a graph (adjacency matrix), and each ghost takes the next step on the shortest path to the player.

## Future Development
- Sound and music
- Multiple levels
- Easy, Medium and Hard modes
- Start and pause menu
- High score saving

