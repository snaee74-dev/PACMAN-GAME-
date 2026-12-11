# PACMAN-GAME-
A Pac-Man-style maze game featuring Oggy and other familiar characters from Oggy and the Cockroaches. Designed especially for kids, with fun characters and enjoyable gameplay to make the gaming experience more entertaining! 
🐱 Oggy Cat – Pac-Man Maze Game (CSE 208 Algorithm Lab)

A Pac-Man-style maze game developed using C and SDL2, featuring characters from Oggy and the Cockroaches. The player controls Oggy, collects milk, earns bonus rewards, and fights against three ghost enemies.

Dijkstra's Algorithm is used for shortest-path finding to help enemies move toward the player through the maze.

Features

- 2D maze navigation with Oggy as the main character.
- Collect milk bottles to increase the score.
- Chicken bonus appears after every five milk collections.
- Three enemies: Dee Dee, Joey, and Marky.
- Each ghost has 3 HP.
- Attack enemies using the Spacebar.
- Dijkstra's Algorithm for enemy pathfinding.
- Three lives with collision detection.
- Scoreboard showing score, remaining milk, and lives.
- Winning and Game Over conditions.

Scoring System

The game has three ways to earn points:

Action| Points
Collect 1 Milk| +10
Collect 5 Milk| +50 Chicken Bonus
Defeat 1 Ghost| +100

Score Calculation

1. Milk Collection

Each milk bottle gives 10 points.

- 1 Milk = 10 points
- 2 Milk = 20 points
- 3 Milk = 30 points
- 4 Milk = 40 points
- 5 Milk = 50 points

2. Chicken Bonus

After every 5 milk collections, a chicken appears near the player's position.

Collecting the chicken gives an additional 50 points.

3. Ghost Defeat

Each ghost has 3 HP. The player can attack ghosts using the Spacebar. When a ghost's HP reaches zero, it is defeated and the player receives 100 points.

Total Score Formula:

Total Score = (Milk Collected × 10) + (Chicken Collected × 50) + (Ghosts Defeated × 100)

Game Controls

Key| Action
↑| Move Up
↓| Move Down
←| Move Left
→| Move Right
Spacebar| Attack Ghost
ESC| Exit Game

Enemy System

The game includes three ghost characters:

- Dee Dee
- Joey
- Marky

Each ghost starts with 3 HP. They follow the player using Dijkstra's shortest-path algorithm. Their movement speed increases as the player's score increases, up to a minimum movement delay.

Life System

- The player starts with 3 lives.
- One life is lost when the player collides with a ghost.
- After collision, Oggy returns to the starting position.
- A short invulnerability period prevents immediate repeated damage.
- The game ends when all lives are lost.

Algorithm Used

Dijkstra's Shortest Path Algorithm

The maze is represented as a graph using an adjacency matrix.

- Each walkable cell represents a vertex.
- Connections between neighboring cells represent edges.
- Each edge has a weight of 1.
- Dijkstra's Algorithm finds the shortest path from a ghost to the player's position.
- Ghosts use the calculated path to move toward the player.

Map and Pathfinding

The game uses a 26 × 20 grid with 32 × 32 pixel tiles. Wall cells are blocked, while open cells are connected to their valid neighboring cells.

Technologies Used

- C Programming Language
- SDL2
- SDL2_image
- Code::Blocks IDE
- Dijkstra's Algorithm
- Graph Representation (Adjacency Matrix)

Game Configuration

Property| Value
Grid Size| 26 × 20
Tile Size| 32 × 32 pixels
Window Resolution| 832 × 640 pixels
Initial Lives| 3
Ghost Count| 3
Ghost HP| 3
Player Movement Delay| 120 ms
Attack Delay| 500 ms

Project Structure

Oggy-Cat-Maze-Game/
│
├── main.c
├── README.md
│
└── images/
    ├── background.png
    ├── ogyy.png
    ├── milk24.png
    ├── chicken2.png
    ├── dee dee.png
    ├── joey2.png
    ├── marky.png
    └── grass.png

How to Run

1. Install Code::Blocks with a compatible MinGW compiler.
2. Install and configure SDL2 and SDL2_image.
3. Add the SDL2 include and library paths.
4. Keep the "images" folder in the same directory as the executable's working directory.
5. Compile and run the project.

Required Libraries:

- SDL2
- SDL2_image

Winning Condition

The player wins when all milk items in the maze are collected.

If the player's lives become zero, the game ends with a Game Over message.

Future Improvements

- Add multiple maze levels.
- Add background music and sound effects.
- Add more characters and animations.
- Save high scores permanently.
- Introduce different difficulty levels.

Project Information

Course: CSE 208 – Algorithm Lab
Project Name: Oggy Cat – Pac-Man Maze Game
Programming Language: C
Development Environment: Code::Blocks
