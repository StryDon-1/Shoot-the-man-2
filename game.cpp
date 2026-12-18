/*******************************************************************************************
*
*   SHOOT THE MAN - a simple 2D game made with raylib
*
*   HOW TO PLAY:
*     - Move with W A S D (or Arrow Keys)
*     - Aim with the mouse
*     - Left Click (or SPACE) to shoot
*     - Survive as long as you can and kill the enemies ("the man") for points
*     - If an enemy touches you, you lose a life. Lose all lives = Game Over
*     - Press R to restart after Game Over
*
*   This code is written to be SIMPLE and EASY TO READ.
*   Everything is in one file, with plain structs and a few functions.
*
********************************************************************************************/

#include "raylib.h"
#include "raymath.h"
#include <stdlib.h> // for rand()
#include <math.h>

//----------------------------------------------------------------------------------
// Constants
//----------------------------------------------------------------------------------
#define SCREEN_WIDTH      1000
#define SCREEN_HEIGHT     700

#define PLAYER_SIZE       22.0f
#define PLAYER_SPEED      260.0f
#define PLAYER_MAX_LIVES  3

#define BULLET_SIZE       6.0f
#define BULLET_SPEED      600.0f
#define MAX_BULLETS       64
#define SHOOT_COOLDOWN    0.2f   // seconds between shots

#define ENEMY_SIZE        24.0f
#define ENEMY_SPEED       90.0f
#define MAX_ENEMIES       32
#define ENEMY_SPAWN_TIME  1.2f   // seconds between enemy spawns

//----------------------------------------------------------------------------------
// Types (simple structs, easy to understand)
//----------------------------------------------------------------------------------
typedef struct Player
{
    Vector2 position;
    int     lives;
    int     score;
} Player;

typedef struct Bullet
{
    Vector2 position;
    Vector2 direction; // normalized direction the bullet travels
    bool    active;
} Bullet;

typedef struct Enemy
{
    Vector2 position;
    bool    active;
} Enemy;

typedef enum GameScreen
{
    SCREEN_PLAYING = 0,
    SCREEN_GAMEOVER
} GameScreen;

//----------------------------------------------------------------------------------
// Global-ish game state (kept simple on purpose)
//----------------------------------------------------------------------------------
static Player player;
static Bullet bullets[MAX_BULLETS];
static Enemy  enemies[MAX_ENEMIES];

static float shootTimer = 0.0f;   // counts down, can shoot when <= 0
static float spawnTimer = 0.0f;   // counts down, spawns enemy when <= 0

static GameScreen currentScreen = SCREEN_PLAYING;

//----------------------------------------------------------------------------------
// Function Declarations
//----------------------------------------------------------------------------------
void InitGame(void);
void UpdateGame(void);
void DrawGame(void);

void SpawnEnemy(void);
void FireBullet(Vector2 fromPosition, Vector2 toDirection);

//----------------------------------------------------------------------------------
// Program main entry point
//----------------------------------------------------------------------------------
int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Shoot The Man");
    SetTargetFPS(60);

    InitGame();

    while (!WindowShouldClose())
    {
        UpdateGame();

        BeginDrawing();
            ClearBackground((Color){ 25, 25, 35, 255 });
            DrawGame();
        EndDrawing();
    }

    CloseWindow();
    return 0;
}

//----------------------------------------------------------------------------------
// Set everything back to a fresh starting state
//----------------------------------------------------------------------------------
void InitGame(void)
{
    player.position = (Vector2){ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
    player.lives    = PLAYER_MAX_LIVES;
    player.score    = 0;

    for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;

    shootTimer = 0.0f;
    spawnTimer = 0.0f;

    currentScreen = SCREEN_PLAYING;
}

//----------------------------------------------------------------------------------
// Create one enemy at a random edge of the screen
//----------------------------------------------------------------------------------
void SpawnEnemy(void)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active)
        {
            // Pick a random side: 0 = top, 1 = bottom, 2 = left, 3 = right
            int side = GetRandomValue(0, 3);
            Vector2 pos = { 0 };

            if (side == 0) pos = (Vector2){ (float)GetRandomValue(0, SCREEN_WIDTH), -ENEMY_SIZE };
            else if (side == 1) pos = (Vector2){ (float)GetRandomValue(0, SCREEN_WIDTH), SCREEN_HEIGHT + ENEMY_SIZE };
            else if (side == 2) pos = (Vector2){ -ENEMY_SIZE, (float)GetRandomValue(0, SCREEN_HEIGHT) };
            else pos = (Vector2){ SCREEN_WIDTH + ENEMY_SIZE, (float)GetRandomValue(0, SCREEN_HEIGHT) };

            enemies[i].position = pos;
            enemies[i].active   = true;
            break;
        }
    }
}

//----------------------------------------------------------------------------------
// Create one bullet traveling in the given direction
//----------------------------------------------------------------------------------
void FireBullet(Vector2 fromPosition, Vector2 toDirection)
{
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active)
        {
            bullets[i].position  = fromPosition;
            bullets[i].direction = toDirection;
            bullets[i].active    = true;
            break;
        }
    }
}

//----------------------------------------------------------------------------------
// Update game logic (called every frame)
//----------------------------------------------------------------------------------
void UpdateGame(void)
{
    float dt = GetFrameTime();

    // --- Restart on Game Over screen ---
    if (currentScreen == SCREEN_GAMEOVER)
    {
        if (IsKeyPressed(KEY_R)) InitGame();
        return; // skip the rest of the logic while on Game Over screen
    }

    // ===========================
    // 1) MOVE THE PLAYER
    // ===========================
    Vector2 moveDir = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    moveDir.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  moveDir.y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  moveDir.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) moveDir.x += 1.0f;

    // Normalize so diagonal movement isn't faster
    if (moveDir.x != 0.0f || moveDir.y != 0.0f)
        moveDir = Vector2Normalize(moveDir);

    player.position.x += moveDir.x * PLAYER_SPEED * dt;
    player.position.y += moveDir.y * PLAYER_SPEED * dt;

    // Keep player inside the screen
    if (player.position.x < PLAYER_SIZE) player.position.x = PLAYER_SIZE;
    if (player.position.x > SCREEN_WIDTH - PLAYER_SIZE) player.position.x = SCREEN_WIDTH - PLAYER_SIZE;
    if (player.position.y < PLAYER_SIZE) player.position.y = PLAYER_SIZE;
    if (player.position.y > SCREEN_HEIGHT - PLAYER_SIZE) player.position.y = SCREEN_HEIGHT - PLAYER_SIZE;

    
    // ===========================
    // 2) SHOOTING
    // ===========================
    shootTimer -= dt;

    bool wantsToShoot = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE);
    if (wantsToShoot && shootTimer <= 0.0f)
    {
        Vector2 target = GetMousePosition();
        Vector2 dir = Vector2Subtract(target, player.position);

        // Avoid a zero-length direction (e.g. if mouse is exactly on player)
        if (Vector2Length(dir) > 0.1f)
        {
            dir = Vector2Normalize(dir);
            FireBullet(player.position, dir);
            shootTimer = SHOOT_COOLDOWN;
        }
    }

    // Move bullets, remove them when they leave the screen
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active) continue;

        bullets[i].position.x += bullets[i].direction.x * BULLET_SPEED * dt;
        bullets[i].position.y += bullets[i].direction.y * BULLET_SPEED * dt;

        if (bullets[i].position.x < -10 || bullets[i].position.x > SCREEN_WIDTH + 10 ||
            bullets[i].position.y < -10 || bullets[i].position.y > SCREEN_HEIGHT + 10)
        {
            bullets[i].active = false;
        }
    }

    // ===========================
    // 3) ENEMIES: spawn + move toward player
    // ===========================
    spawnTimer -= dt;
    if (spawnTimer <= 0.0f)
    {
        SpawnEnemy();
        spawnTimer = ENEMY_SPAWN_TIME;
    }

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active) continue;

        Vector2 dir = Vector2Subtract(player.position, enemies[i].position);
        if (Vector2Length(dir) > 0.1f) dir = Vector2Normalize(dir);

        enemies[i].position.x += dir.x * ENEMY_SPEED * dt;
        enemies[i].position.y += dir.y * ENEMY_SPEED * dt;
    }

    // ===========================
    // 4) COLLISIONS
    // ===========================

    // Bullet vs Enemy -> enemy dies, score goes up
    for (int b = 0; b < MAX_BULLETS; b++)
    {
        if (!bullets[b].active) continue;

        for (int e = 0; e < MAX_ENEMIES; e++)
        {
            if (!enemies[e].active) continue;

            float distance = Vector2Distance(bullets[b].position, enemies[e].position);
            if (distance < (BULLET_SIZE + ENEMY_SIZE) / 2.0f)
            {
                bullets[b].active = false;
                enemies[e].active = false;
                player.score += 10;
                break;
            }
        }
    }

    // Enemy vs Player -> player loses a life, enemy disappears
    for (int e = 0; e < MAX_ENEMIES; e++)
    {
        if (!enemies[e].active) continue;

        float distance = Vector2Distance(player.position, enemies[e].position);
        if (distance < (PLAYER_SIZE + ENEMY_SIZE) / 2.0f)
        {
            enemies[e].active = false;
            player.lives -= 1;

            if (player.lives <= 0) currentScreen = SCREEN_GAMEOVER;
        }
    }
}

//----------------------------------------------------------------------------------
// Draw everything (called every frame, after UpdateGame)
//----------------------------------------------------------------------------------
void DrawGame(void)
{
    // --- Draw bullets ---
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (bullets[i].active)
            DrawCircleV(bullets[i].position, BULLET_SIZE, YELLOW);
    }

    // --- Draw enemies ("the man") as red squares ---
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active)
        {
            Rectangle rec = {
                enemies[i].position.x - ENEMY_SIZE / 2,
                enemies[i].position.y - ENEMY_SIZE / 2,
                ENEMY_SIZE, ENEMY_SIZE
            };
            DrawRectangleRec(rec, RED);
        }
    }

    // --- Draw player as a green circle, plus a line showing aim direction ---
    DrawCircleV(player.position, PLAYER_SIZE, GREEN);

    Vector2 mouse = GetMousePosition();
    Vector2 aimDir = Vector2Subtract(mouse, player.position);
    if (Vector2Length(aimDir) > 0.1f)
    {
        aimDir = Vector2Normalize(aimDir);
        Vector2 aimEnd = Vector2Add(player.position, Vector2Scale(aimDir, PLAYER_SIZE + 14));
        DrawLineEx(player.position, aimEnd, 3.0f, DARKGREEN);
    }

    // --- Draw crosshair at mouse ---
    DrawCircleLines((int)mouse.x, (int)mouse.y, 10, WHITE);

    // --- UI: Score + Lives ---
    DrawText(TextFormat("Score: %d", player.score), 20, 20, 24, WHITE);
    DrawText(TextFormat("Lives: %d", player.lives), 20, 50, 24, WHITE);

    DrawText("WASD/Arrows = Move | Mouse = Aim | Click/Space = Shoot", 20, SCREEN_HEIGHT - 30, 18, LIGHTGRAY);

    // --- Game Over screen ---
    if (currentScreen == SCREEN_GAMEOVER)
    {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 160 });

        const char *gameOverText = "GAME OVER";
        int fontSize = 60;
        int textWidth = MeasureText(gameOverText, fontSize);
        DrawText(gameOverText, SCREEN_WIDTH / 2 - textWidth / 2, SCREEN_HEIGHT / 2 - 80, fontSize, RED);

        const char *scoreText = TextFormat("Final Score: %d", player.score);
        int scoreWidth = MeasureText(scoreText, 30);
        DrawText(scoreText, SCREEN_WIDTH / 2 - scoreWidth / 2, SCREEN_HEIGHT / 2, 30, WHITE);

        const char *restartText = "Press R to Restart";
        int restartWidth = MeasureText(restartText, 24);
        DrawText(restartText, SCREEN_WIDTH / 2 - restartWidth / 2, SCREEN_HEIGHT / 2 + 50, 24, LIGHTGRAY);
    }
}