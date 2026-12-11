#include <SDL.h>
#include <SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <stdbool.h>

#define COLS 26
#define ROWS 20
#define TILE 32
#define WIN_W (COLS * TILE)
#define WIN_H (ROWS * TILE)
#define VERTICES (ROWS * COLS)

#define IMG_BG      "images/background.png"
#define IMG_PLAYER  "images/ogyy.png"
#define IMG_MILK    "images/milk24.png"
#define IMG_CHICKEN "images/chicken2.png"
#define IMG_GHOST1  "images/dee dee.png"
#define IMG_GHOST2  "images/joey2.png"
#define IMG_GHOST3  "images/marky.png"
#define IMG_WALL    "images/grass.png"

#define PLAYER_DELAY 120
#define ATTACK_DELAY 500
#define GHOST_HP 3

static const char *LEFT[ROWS] = {
    "#############",
    "#............",
    "#.####.#####.",
    "#............",
    "#.####.###.##",
    "#......#.....",
    "#.#..#.#.#.##",
    "#............",
    "#.##.####.###",
    "#............",
    "#.#..........",
    "#...#........",
    "#.##.##.#.###",
    "#............",
    "#.#.####.#.##",
    "#............",
    "#.####.#.#.##",
    "#............",
    "#.##.##.###..",
    "#############"
};

typedef struct {
    int x, y;
} Pt;

typedef struct {
    int x, y;
    int hp;
    int alive;
    Uint32 delay;
    Uint32 lastMove;
    SDL_Texture *tex;
} Ghost;

static char map[ROWS][COLS];
static int milk[ROWS][COLS];
static int graph[VERTICES][VERTICES];

static int px = 12, py = 17;
static int faceX = 1, faceY = 0;

static int score = 0;
static int lives = 3;
static int milkLeft = 0;
static int milkEaten = 0;

static int chickenX, chickenY;
static int chickenActive = 0;
static int chickenPending = 0;

static int running = 1;
static int gameOver = 0;
static int win_ = 0;

static Uint32 lastPlayerMove = 0;
static Uint32 lastAttack = 0;
static Uint32 invulnerableUntil = 0;

static int keyLeft = 0;
static int keyRight = 0;
static int keyUp = 0;
static int keyDown = 0;

/* ------------------------------------------------
   MAP
------------------------------------------------ */

static int isWall(int x, int y) {

    if (x < 0 || y < 0 || x >= COLS || y >= ROWS)
        return 1;

    return map[y][x] == '#';
}

static int cellId(int x, int y) {
    return y * COLS + x;
}

static void fillReach(int x, int y,
                      int seen[ROWS][COLS]) {

    if (isWall(x, y) || seen[y][x])
        return;

    seen[y][x] = 1;

    fillReach(x + 1, y, seen);
    fillReach(x - 1, y, seen);
    fillReach(x, y + 1, seen);
    fillReach(x, y - 1, seen);
}

static void buildMap(int startX, int startY) {

    int seen[ROWS][COLS];
    int r, c;

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < 13; c++) {
            map[r][c] = LEFT[r][c];
            map[r][COLS - 1 - c] = LEFT[r][c];
        }
    }

    memset(seen, 0, sizeof(seen));

    fillReach(startX, startY, seen);

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            if (map[r][c] == '.' && !seen[r][c])
                map[r][c] = '#';
        }
    }
}

/* ------------------------------------------------
   GRAPH
------------------------------------------------ */

static void buildGraph(void) {

    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};

    int x, y, d;

    memset(graph, 0, sizeof(graph));

    for (y = 0; y < ROWS; y++) {
        for (x = 0; x < COLS; x++) {

            if (isWall(x, y))
                continue;

            for (d = 0; d < 4; d++) {

                int nx = x + dx[d];
                int ny = y + dy[d];

                if (!isWall(nx, ny)) {
                    graph[cellId(x, y)][cellId(nx, ny)] = 1;
                    graph[cellId(nx, ny)][cellId(x, y)] = 1;
                }
            }
        }
    }
}

/* ------------------------------------------------
   DIJKSTRA ALGORITHM
------------------------------------------------ */

static int findMinimum(int vertices,
                       int distance[],
                       bool visited[]) {

    int minDistance = INT_MAX;
    int minVertex = -1;
    int i;

    for (i = 0; i < vertices; i++) {
        if (!visited[i] && distance[i] < minDistance) {
            minDistance = distance[i];
            minVertex = i;
        }
    }

    return minVertex;
}

static void dijkstra(int vertices,
                     int source,
                     int target,
                     int distance[],
                     int parent[]) {

    bool visited[VERTICES];
    int i, j;

    for (i = 0; i < vertices; i++) {
        distance[i] = INT_MAX;
        parent[i] = -1;
        visited[i] = false;
    }

    distance[source] = 0;

    for (i = 0; i < vertices; i++) {

        int currentVertex =
            findMinimum(vertices, distance, visited);

        if (currentVertex == -1)
            break;

        if (currentVertex == target)
            break;

        visited[currentVertex] = true;

        for (j = 0; j < vertices; j++) {

            if (graph[currentVertex][j] != 0 &&
                !visited[j] &&
                distance[currentVertex] != INT_MAX &&
                distance[currentVertex] +
                graph[currentVertex][j] < distance[j]) {

                distance[j] =
                    distance[currentVertex] +
                    graph[currentVertex][j];

                parent[j] = currentVertex;
            }
        }
    }
}

static int firstStep(int parent[],
                     int source,
                     int vertex) {

    if (parent[vertex] == source)
        return vertex;

    if (parent[vertex] == -1)
        return source;

    return firstStep(parent, source, parent[vertex]);
}

static Pt dijkstraNext(int sx, int sy,
                       int tx, int ty) {

    int distance[VERTICES];
    int parent[VERTICES];

    int source = cellId(sx, sy);
    int target = cellId(tx, ty);

    Pt p = {sx, sy};

    if (source == target)
        return p;

    dijkstra(VERTICES, source, target, distance, parent);

    if (distance[target] == INT_MAX)
        return p;

    int next = firstStep(parent, source, target);

    p.x = next % COLS;
    p.y = next / COLS;

    return p;
}

/* ------------------------------------------------
   LOAD IMAGES
------------------------------------------------ */

static SDL_Texture *loadTex(SDL_Renderer *ren,
                            SDL_Window *win,
                            const char *path) {

    SDL_Surface *s = IMG_Load(path);

    if (!s) {

        char msg[512];

        snprintf(msg, sizeof(msg),
                 "Image load failed:\n%s\n%s",
                 path, IMG_GetError());

        SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR, "Pac-Man", msg, win
        );

        return NULL;
    }

    SDL_Texture *t = SDL_CreateTextureFromSurface(ren, s);

    SDL_FreeSurface(s);

    return t;
}

static void drawTile(SDL_Renderer *ren,
                     SDL_Texture *tex,
                     int x, int y, int inset) {

    SDL_Rect dst;

    dst.x = x * TILE + inset;
    dst.y = y * TILE + inset;
    dst.w = TILE - 2 * inset;
    dst.h = TILE - 2 * inset;

    SDL_RenderCopy(ren, tex, NULL, &dst);
}

/* ------------------------------------------------
   SCOREBOARD DIGITS
------------------------------------------------ */

static const unsigned char digits[10][5] = {
    {7,5,5,5,7},
    {2,6,2,2,7},
    {7,1,7,4,7},
    {7,1,7,1,7},
    {5,5,7,1,1},
    {7,4,7,1,7},
    {7,4,7,5,7},
    {7,1,1,1,1},
    {7,5,7,5,7},
    {7,5,7,1,7}
};

static void drawDigit(SDL_Renderer *ren,
                      int digit, int x, int y) {

    int r, c;

    if (digit < 0 || digit > 9)
        return;

    for (r = 0; r < 5; r++) {
        for (c = 0; c < 3; c++) {

            if (digits[digit][r] & (1 << (2-c))) {

                SDL_Rect rect = {
                    x + c * 3,
                    y + r * 3,
                    3, 3
                };

                SDL_RenderFillRect(ren, &rect);
            }
        }
    }
}

static void drawNumber(SDL_Renderer *ren,
                       int number, int x, int y) {

    char str[16];

    snprintf(str, sizeof(str), "%d", number);

    int i;

    for (i = 0; str[i] != '\0'; i++) {
        drawDigit(ren, str[i] - '0', x + i * 12, y);
    }
}

static void drawHUD(SDL_Renderer *ren) {

    SDL_Rect panel = {5, 5, 230, 25};

    SDL_SetRenderDrawColor(ren, 0, 0, 0, 220);
    SDL_RenderFillRect(ren, &panel);

    SDL_SetRenderDrawColor(ren, 255, 255, 0, 255);
    drawNumber(ren, score, 12, 12);

    SDL_SetRenderDrawColor(ren, 0, 255, 255, 255);
    drawNumber(ren, milkLeft, 100, 12);

    SDL_SetRenderDrawColor(ren, 255, 80, 80, 255);
    drawNumber(ren, lives, 190, 12);
}

/* ------------------------------------------------
   CHICKEN
   Chicken appears in front of Pac-Man.
------------------------------------------------ */

static int isGhostAt(int x, int y, Ghost ghosts[]) {

    int i;

    for (i = 0; i < 3; i++) {
        if (ghosts[i].alive &&
            ghosts[i].x == x &&
            ghosts[i].y == y) {
            return 1;
        }
    }

    return 0;
}

static int canPlaceChicken(int x, int y, Ghost ghosts[]) {

    if (isWall(x, y))
        return 0;

    if (x == px && y == py)
        return 0;

    if (isGhostAt(x, y, ghosts))
        return 0;

    return 1;
}

static void spawnChicken(Ghost ghosts[]) {

    int dx[4];
    int dy[4];

    int i;
    int x, y;

    /*
       First: directly in front.
       Then: right side, left side, backward.
    */

    dx[0] = faceX;
    dy[0] = faceY;

    dx[1] = -faceY;
    dy[1] = faceX;

    dx[2] = faceY;
    dy[2] = -faceX;

    dx[3] = -faceX;
    dy[3] = -faceY;

    for (i = 0; i < 4; i++) {

        x = px + dx[i];
        y = py + dy[i];

        if (canPlaceChicken(x, y, ghosts)) {

            chickenX = x;
            chickenY = y;
            chickenActive = 1;

            printf("Chicken appeared in front of Pac-Man!\n");

            return;
        }
    }

    /*
       If all four nearby cells are blocked,
       chicken will wait until a nearby cell becomes free.
    */

    chickenActive = 0;
}

static void updateChicken(Ghost ghosts[]) {

    if (chickenPending > 0 && !chickenActive) {
        spawnChicken(ghosts);
    }
}

/* ------------------------------------------------
   PACMAN MOVEMENT
------------------------------------------------ */

static void handleMovement(Uint32 now) {

    int dx = 0;
    int dy = 0;

    if (keyLeft)
        dx = -1;
    else if (keyRight)
        dx = 1;
    else if (keyUp)
        dy = -1;
    else if (keyDown)
        dy = 1;

    if (dx == 0 && dy == 0)
        return;

    if (now - lastPlayerMove < PLAYER_DELAY)
        return;

    faceX = dx;
    faceY = dy;

    int nx = px + dx;
    int ny = py + dy;

    if (!isWall(nx, ny)) {
        px = nx;
        py = ny;
    }

    lastPlayerMove = now;
}

/* ------------------------------------------------
   PLAYER ATTACK
------------------------------------------------ */

static void playerAttack(Ghost ghosts[],
                         Uint32 now) {

    int i;

    if (now - lastAttack < ATTACK_DELAY)
        return;

    lastAttack = now;

    int targetX = px + faceX;
    int targetY = py + faceY;

    for (i = 0; i < 3; i++) {

        if (!ghosts[i].alive)
            continue;

        if (ghosts[i].x == targetX &&
            ghosts[i].y == targetY) {

            ghosts[i].hp--;

            printf("Ghost %d HP: %d\n", i + 1, ghosts[i].hp);

            if (ghosts[i].hp <= 0) {

                ghosts[i].alive = 0;
                score += 100;

                printf("Ghost defeated! +100\n");
            }

            return;
        }
    }
}

/* ------------------------------------------------
   GHOST MOVEMENT AND SPEED
------------------------------------------------ */

static void moveGhosts(Ghost ghosts[],
                       Uint32 now) {

    int i;
    int speedLevel = score / 50;

    for (i = 0; i < 3; i++) {

        if (!ghosts[i].alive)
            continue;

        int newDelay = 380 + i * 40 - speedLevel * 30;

        if (newDelay < 150)
            newDelay = 150;

        ghosts[i].delay = (Uint32)newDelay;

        if (now - ghosts[i].lastMove >= ghosts[i].delay) {

            Pt next = dijkstraNext(
                ghosts[i].x,
                ghosts[i].y,
                px, py
            );

            ghosts[i].x = next.x;
            ghosts[i].y = next.y;

            ghosts[i].lastMove = now;
        }
    }
}

/* ------------------------------------------------
   COLLISION
------------------------------------------------ */

static void checkCollision(Ghost ghosts[],
                           Uint32 now) {

    int i;

    if (now < invulnerableUntil)
        return;

    for (i = 0; i < 3; i++) {

        if (ghosts[i].alive &&
            ghosts[i].x == px &&
            ghosts[i].y == py) {

            lives--;

            printf("Life lost! Lives: %d\n", lives);

            if (lives <= 0) {
                gameOver = 1;
                return;
            }

            px = 12;
            py = 17;

            faceX = 1;
            faceY = 0;

            keyLeft = keyRight = 0;
            keyUp = keyDown = 0;

            invulnerableUntil = now + 1500;

            return;
        }
    }
}

/* ------------------------------------------------
   MAIN
------------------------------------------------ */

int main(int argc, char *argv[]) {

    SDL_Window *win = NULL;
    SDL_Renderer *ren = NULL;

    SDL_Texture *texBg = NULL;
    SDL_Texture *texPlayer = NULL;
    SDL_Texture *texMilk = NULL;
    SDL_Texture *texChicken = NULL;
    SDL_Texture *texWall = NULL;

    Ghost ghosts[3] = {0};

    int r, c, i;

    Uint32 now;

    char title[160];

    (void)argc;
    (void)argv;

    srand((unsigned)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL Error: %s\n", SDL_GetError());
        return 1;
    }

    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);

    win = SDL_CreateWindow(
        "Pac-Man Fighting Game",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIN_W, WIN_H,
        SDL_WINDOW_SHOWN
    );

    if (!win) {
        printf("Window Error: %s\n", SDL_GetError());
        goto cleanup;
    }

    ren = SDL_CreateRenderer(
        win, -1,
        SDL_RENDERER_ACCELERATED |
        SDL_RENDERER_PRESENTVSYNC
    );

    if (!ren)
        ren = SDL_CreateRenderer(
            win, -1, SDL_RENDERER_SOFTWARE
        );

    if (!ren) {
        printf("Renderer Error: %s\n", SDL_GetError());
        goto cleanup;
    }

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    texBg = loadTex(ren, win, IMG_BG);
    texPlayer = loadTex(ren, win, IMG_PLAYER);
    texMilk = loadTex(ren, win, IMG_MILK);
    texChicken = loadTex(ren, win, IMG_CHICKEN);
    texWall = loadTex(ren, win, IMG_WALL);

    ghosts[0].tex = loadTex(ren, win, IMG_GHOST1);
    ghosts[1].tex = loadTex(ren, win, IMG_GHOST2);
    ghosts[2].tex = loadTex(ren, win, IMG_GHOST3);

    if (!texBg || !texPlayer || !texMilk ||
        !texChicken || !texWall ||
        !ghosts[0].tex || !ghosts[1].tex ||
        !ghosts[2].tex) {
        goto cleanup;
    }

    buildMap(px, py);
    buildGraph();

    ghosts[0].x = 1;
    ghosts[0].y = 1;

    ghosts[1].x = 24;
    ghosts[1].y = 1;

    ghosts[2].x = 13;
    ghosts[2].y = 9;

    for (i = 0; i < 3; i++) {

        ghosts[i].hp = GHOST_HP;
        ghosts[i].alive = 1;
        ghosts[i].delay = 380 + i * 40;
        ghosts[i].lastMove = 0;
    }

    /* Place milk */

    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {

            milk[r][c] = 0;

            if (map[r][c] == '.' &&
                !(c == px && r == py)) {

                milk[r][c] = 1;
                milkLeft++;
            }
        }
    }

    SDL_ShowSimpleMessageBox(
        SDL_MESSAGEBOX_INFORMATION,
        "GAME START",
        "Welcome to Pac-Man!\n\n"
        "Arrow Keys = Move\n"
        "SPACE = Attack Ghost\n\n"
        "Collect 5 Milk bottles to get Chicken!\n"
        "Chicken appears in front of Pac-Man.\n"
        "Each Milk = 10 points\n"
        "Each Chicken = 50 points\n\n"
        "Good Luck!",
        win
    );

    SDL_RaiseWindow(win);

    /* MAIN GAME LOOP */

    while (running) {

        SDL_Event e;

        now = SDL_GetTicks();

        while (SDL_PollEvent(&e)) {

            if (e.type == SDL_QUIT)
                running = 0;

            if (e.type == SDL_KEYDOWN) {

                if (e.key.keysym.sym == SDLK_ESCAPE)
                    running = 0;

                if (e.key.keysym.sym == SDLK_LEFT)
                    keyLeft = 1;

                if (e.key.keysym.sym == SDLK_RIGHT)
                    keyRight = 1;

                if (e.key.keysym.sym == SDLK_UP)
                    keyUp = 1;

                if (e.key.keysym.sym == SDLK_DOWN)
                    keyDown = 1;

                if (e.key.keysym.sym == SDLK_SPACE &&
                    e.key.repeat == 0) {

                    playerAttack(ghosts, now);
                }
            }

            if (e.type == SDL_KEYUP) {

                if (e.key.keysym.sym == SDLK_LEFT)
                    keyLeft = 0;

                if (e.key.keysym.sym == SDLK_RIGHT)
                    keyRight = 0;

                if (e.key.keysym.sym == SDLK_UP)
                    keyUp = 0;

                if (e.key.keysym.sym == SDLK_DOWN)
                    keyDown = 0;
            }
        }

        if (!running)
            break;

        now = SDL_GetTicks();

        /* 1. Player Movement */

        handleMovement(now);

        /* 2. Collect Milk */

        if (milk[py][px]) {

            milk[py][px] = 0;

            milkLeft--;
            milkEaten++;

            score += 10;

            printf("Milk collected! Score: %d\n", score);

            /* Every 5 milk: one chicken reward */

            if (milkEaten % 5 == 0) {

                chickenPending++;

                updateChicken(ghosts);
            }
        }

        /*
           Retry spawning if a chicken is waiting
           because all nearby cells were blocked.
        */

        updateChicken(ghosts);

        /* 3. Collect Chicken */

        if (chickenActive &&
            px == chickenX &&
            py == chickenY) {

            chickenActive = 0;

            if (chickenPending > 0)
                chickenPending--;

            score += 50;

            printf("Chicken collected! Score: %d\n", score);

            updateChicken(ghosts);
        }

        /* 4. Ghost Movement with Dijkstra */

        moveGhosts(ghosts, now);

        /* 5. Collision */

        checkCollision(ghosts, now);

        /* 6. Check Winning */

        if (milkLeft == 0)
            win_ = 1;

        snprintf(title, sizeof(title),
                 "Pac-Man | Score: %d | Milk: %d | Lives: %d",
                 score, milkLeft, lives);

        SDL_SetWindowTitle(win, title);

        /* DRAW GAME */

        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);

        /* Background */

        for (r = 0; r < ROWS; r++) {
            for (c = 0; c < COLS; c++) {
                drawTile(ren, texBg, c, r, 0);
            }
        }

        /* Walls and Milk */

        for (r = 0; r < ROWS; r++) {
            for (c = 0; c < COLS; c++) {

                if (map[r][c] == '#') {
                    drawTile(ren, texWall, c, r, 0);
                }
                else if (milk[r][c]) {
                    drawTile(ren, texMilk, c, r, 4);
                }
            }
        }

        /* Chicken */

        if (chickenActive) {
            drawTile(ren, texChicken,
                     chickenX, chickenY, 2);
        }

        /* Pac-Man */

        drawTile(ren, texPlayer, px, py, 0);

        /* Ghosts */

        for (i = 0; i < 3; i++) {

            if (ghosts[i].alive) {
                drawTile(ren, ghosts[i].tex,
                         ghosts[i].x,
                         ghosts[i].y, 0);
            }
        }

        /* Scoreboard */

        drawHUD(ren);

        SDL_RenderPresent(ren);

        /* GAME OVER / WIN */

        if (gameOver || win_) {

            char msg[200];

            snprintf(msg, sizeof(msg),
                     "%s\n\n"
                     "Final Score: %d\n"
                     "Milk Collected: %d\n"
                     "Lives: %d\n"
                     "Ghosts Defeated: %d",
                     gameOver ? "GAME OVER!" : "YOU WIN!",
                     score,
                     milkEaten,
                     lives,
                     (ghosts[0].alive == 0) +
                     (ghosts[1].alive == 0) +
                     (ghosts[2].alive == 0));

            SDL_ShowSimpleMessageBox(
                SDL_MESSAGEBOX_INFORMATION,
                gameOver ? "GAME OVER" : "YOU WIN!",
                msg,
                win
            );

            running = 0;
        }

        SDL_Delay(5);
    }

cleanup:

    if (texBg) SDL_DestroyTexture(texBg);
    if (texPlayer) SDL_DestroyTexture(texPlayer);
    if (texMilk) SDL_DestroyTexture(texMilk);
    if (texChicken) SDL_DestroyTexture(texChicken);
    if (texWall) SDL_DestroyTexture(texWall);

    for (i = 0; i < 3; i++) {
        if (ghosts[i].tex)
            SDL_DestroyTexture(ghosts[i].tex);
    }

    if (ren)
        SDL_DestroyRenderer(ren);

    if (win)
        SDL_DestroyWindow(win);

    IMG_Quit();
    SDL_Quit();

    return 0;
}
