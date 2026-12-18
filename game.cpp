/*******************************************************************************************
*   SHOOT THE MAN - simple raylib game (beginner-friendly version)
*
*   CONTROLS:
*     WASD / Arrows = move     Mouse = aim     Click or SPACE = shoot
*     R = restart after Game Over
*******************************************************************************************/

#include "raylib.h"
#include "raymath.h"

#define SCREEN_W 1000
#define SCREEN_H 700

#define PLAYER_SIZE   22
#define PLAYER_SPEED  260
#define PLAYER_LIVES  3

#define BULLET_SIZE   6
#define BULLET_SPEED  600
#define MAX_BULLETS   64
#define SHOOT_DELAY   0.2f

#define ENEMY_SIZE    24
#define ENEMY_SPEED   90
#define MAX_ENEMIES   32
#define SPAWN_DELAY   1.2f

// --- Everything the game needs to remember, in one place ---
typedef struct {
    Vector2 pos;
    bool active;
} Thing; // used for both bullets and enemies - same shape, different speed

Vector2 playerPos;
int     lives;
int     score;
bool    gameOver;

Thing bullets[MAX_BULLETS];
Vector2 bulletDir[MAX_BULLETS]; // kept separate to keep Thing simple

Thing enemies[MAX_ENEMIES];

float shootTimer;
float spawnTimer;

// --- Helper: move a point toward/away using a direction, normalized ---
Vector2 DirTo(Vector2 from, Vector2 to)
{
    Vector2 d = Vector2Subtract(to, from);
    if (Vector2Length(d) > 0.1f) d = Vector2Normalize(d);
    return d;
}

void ResetGame(void)
{
    playerPos = (Vector2){ SCREEN_W / 2.0f, SCREEN_H / 2.0f };
    lives = PLAYER_LIVES;
    score = 0;
    gameOver = false;

    for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;

    shootTimer = 0;
    spawnTimer = 0;
}

void SpawnEnemy(void)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (enemies[i].active) continue;

        // Just pick a random point further from the screen than its edges,
        // then clamp it so it always ends up just outside one of the 4 sides.
        float x = (float)GetRandomValue(-50, SCREEN_W + 50);
        float y = (float)GetRandomValue(-50, SCREEN_H + 50);
        if (x > 0 && x < SCREEN_W) y = (y < SCREEN_H / 2) ? -30 : SCREEN_H + 30;

        enemies[i].pos = (Vector2){ x, y };
        enemies[i].active = true;
        return;
    }
}

void Shoot(void)
{
    Vector2 dir = DirTo(playerPos, GetMousePosition());
    if (dir.x == 0 && dir.y == 0) return; // mouse is exactly on the player, skip

    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (bullets[i].active) continue;
        bullets[i].pos = playerPos;
        bulletDir[i] = dir;
        bullets[i].active = true;
        return;
    }
}

void UpdateGame(void)
{
    float dt = GetFrameTime();

    if (gameOver)
    {
        if (IsKeyPressed(KEY_R)) ResetGame();
        return;
    }

    // --- Move player ---
    Vector2 move = { 0 };
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    move.y -= 1;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  move.y += 1;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  move.x -= 1;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1;
    if (move.x != 0 || move.y != 0) move = Vector2Normalize(move);

    playerPos.x += move.x * PLAYER_SPEED * dt;
    playerPos.y += move.y * PLAYER_SPEED * dt;

    // keep the player on screen
    playerPos.x = Clamp(playerPos.x, PLAYER_SIZE, SCREEN_W - PLAYER_SIZE);
    playerPos.y = Clamp(playerPos.y, PLAYER_SIZE, SCREEN_H - PLAYER_SIZE);

    // --- Shooting ---
    shootTimer -= dt;
    bool wantsToShoot = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE);
    if (wantsToShoot && shootTimer <= 0)
    {
        Shoot();
        shootTimer = SHOOT_DELAY;
    }

    // move bullets, delete them once off-screen
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active) continue;
        bullets[i].pos.x += bulletDir[i].x * BULLET_SPEED * dt;
        bullets[i].pos.y += bulletDir[i].y * BULLET_SPEED * dt;

        if (bullets[i].pos.x < -10 || bullets[i].pos.x > SCREEN_W + 10 ||
            bullets[i].pos.y < -10 || bullets[i].pos.y > SCREEN_H + 10)
            bullets[i].active = false;
    }

    // --- Enemies: spawn over time, then walk toward the player ---
    spawnTimer -= dt;
    if (spawnTimer <= 0) { SpawnEnemy(); spawnTimer = SPAWN_DELAY; }

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active) continue;
        Vector2 dir = DirTo(enemies[i].pos, playerPos);
        enemies[i].pos.x += dir.x * ENEMY_SPEED * dt;
        enemies[i].pos.y += dir.y * ENEMY_SPEED * dt;
    }

    // --- Collisions ---
    for (int b = 0; b < MAX_BULLETS; b++)
    {
        if (!bullets[b].active) continue;
        for (int e = 0; e < MAX_ENEMIES; e++)
        {
            if (!enemies[e].active) continue;
            if (Vector2Distance(bullets[b].pos, enemies[e].pos) < (BULLET_SIZE + ENEMY_SIZE) / 2.0f)
            {
                bullets[b].active = false;
                enemies[e].active = false;
                score += 10;
                break; // this bullet is used up, stop checking more enemies
            }
        }
    }

    for (int e = 0; e < MAX_ENEMIES; e++)
    {
        if (!enemies[e].active) continue;
        if (Vector2Distance(playerPos, enemies[e].pos) < (PLAYER_SIZE + ENEMY_SIZE) / 2.0f)
        {
            enemies[e].active = false;
            lives--;
            if (lives <= 0) gameOver = true;
        }
    }
}

void DrawGame(void)
{
    for (int i = 0; i < MAX_BULLETS; i++)
        if (bullets[i].active) DrawCircleV(bullets[i].pos, BULLET_SIZE, YELLOW);

    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].active)
            DrawRectangle((int)enemies[i].pos.x - ENEMY_SIZE/2, (int)enemies[i].pos.y - ENEMY_SIZE/2,
                          ENEMY_SIZE, ENEMY_SIZE, RED);

    DrawCircleV(playerPos, PLAYER_SIZE, GREEN);

    Vector2 aim = DirTo(playerPos, GetMousePosition());
    if (aim.x != 0 || aim.y != 0)
        DrawLineEx(playerPos, Vector2Add(playerPos, Vector2Scale(aim, PLAYER_SIZE + 14)), 3, DARKGREEN);

    DrawCircleLines(GetMouseX(), GetMouseY(), 10, WHITE);

    DrawText(TextFormat("Score: %d", score), 20, 20, 24, WHITE);
    DrawText(TextFormat("Lives: %d", lives), 20, 50, 24, WHITE);
    DrawText("WASD/Arrows = Move | Mouse = Aim | Click/Space = Shoot", 20, SCREEN_H - 30, 18, LIGHTGRAY);

    if (gameOver)
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 0, 0, 0, 160 });
        DrawText("GAME OVER", SCREEN_W/2 - MeasureText("GAME OVER", 60)/2, SCREEN_H/2 - 80, 60, RED);

        const char *scoreText = TextFormat("Final Score: %d", score);
        DrawText(scoreText, SCREEN_W/2 - MeasureText(scoreText, 30)/2, SCREEN_H/2, 30, WHITE);

        DrawText("Press R to Restart", SCREEN_W/2 - MeasureText("Press R to Restart", 24)/2,
                  SCREEN_H/2 + 50, 24, LIGHTGRAY);
    }
}

int main(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "Shoot The Man");
    SetTargetFPS(60);
    ResetGame();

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
