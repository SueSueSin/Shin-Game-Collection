#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// ---------------------------------------------------------
//  システム共通設定
// ---------------------------------------------------------
// ★修正: 画面サイズを 800x600 に変更（少しコンパクトに）
const int screenWidth = 800;
const int screenHeight = 600;

// ★修正: 拡大率を 1.25倍 に変更 (640x1.25=800, 480x1.25=600)
const float globalScale = 1.25f; 

typedef enum {
    SCENE_TITLE,
    SCENE_SELECT,
    SCENE_PONG_PLAY,
    SCENE_PONG_CLEAR,
    SCENE_PONG_GAMEOVER,
    SCENE_PONG_ALL_CLEAR,
    SCENE_RUNNER_TITLE, 
    SCENE_RUNNER_READY,
    SCENE_RUNNER_PLAY,
    SCENE_RUNNER_GAMEOVER
} GlobalScene;

GlobalScene currentScene = SCENE_TITLE;

// ---------------------------------------------------------
//  GAME 1: BLOCK PONG
// ---------------------------------------------------------
#define PONG_MAX_ROWS 16
#define PONG_MAX_COLS 14

typedef struct {
    Rectangle rect;
    bool active;
    Color color;
} PongBlock;

int pong_level = 1;
PongBlock pong_blocks[PONG_MAX_ROWS][PONG_MAX_COLS];
int pong_rows = 0;
int pong_cols = 0;
float pong_ballRadius = 0.0f;
float pong_initialSpeedX = 0.0f;
Rectangle pong_paddle;
Vector2 pong_ballPos;
Vector2 pong_ballSpeed;
bool pong_ballMoving = false;

void DrawPixelArt(const char* map, int w, int h, int x, int y, int scale, Color c1, Color c2, Color c3) {
    for (int i = 0; i < w * h; i++) {
        char p = map[i];
        if (p == '0') continue;
        Color c = WHITE;
        if (p == '1') c = c1; else if (p == '2') c = c2; else if (p == '3') c = c3;
        DrawRectangle(x + (i%w)*scale, y + (i/w)*scale, scale, scale, c);
    }
}

void InitPongLevel(int level) {
    pong_level = level;
    if (level == 1) {
        pong_rows = 8; pong_cols = 5; 
        pong_ballRadius = 10.0f * globalScale; 
        pong_initialSpeedX = -5.2f * globalScale;
        int blockW = 30 * globalScale;
        int blockH = 40 * globalScale;
        int spacing = 10 * globalScale;
        int startX = screenWidth - (pong_cols * (blockW + spacing)) - (50 * globalScale);
        for (int i=0; i<PONG_MAX_ROWS; i++) for (int j=0; j<PONG_MAX_COLS; j++) {
            if (i<pong_rows && j<pong_cols) {
                pong_blocks[i][j].rect = (Rectangle){startX + j*(blockW+spacing), (50*globalScale) + i*(blockH+spacing), blockW, blockH};
                pong_blocks[i][j].active = true;
                pong_blocks[i][j].color = (j%2==0)? ORANGE : GOLD;
            } else pong_blocks[i][j].active = false;
        }
    } 
    else if (level == 2) {
        // ★修正: レベル2のブロックを縦長にして、画面の隙間を埋める！
        pong_rows = 10; pong_cols = 8; 
        pong_ballRadius = 8.0f * globalScale; 
        pong_initialSpeedX = -5.5f * globalScale;
        
        // Unscaled: H=38, Spacing=8 -> Scaled(1.25): H=47.5, S=10. Total unit=57.5.
        // 10 rows * 57.5 = 575px height. Screen 600. Almost full!
        int blockW = 25 * globalScale;
        int blockH = 36 * globalScale; // ★高さを増やした
        int spacing = 8 * globalScale;
        int startX = screenWidth - (pong_cols * (blockW + spacing)) - (40 * globalScale);

        for (int i=0; i<PONG_MAX_ROWS; i++) for (int j=0; j<PONG_MAX_COLS; j++) {
            if (i<pong_rows && j<pong_cols) {
                // startYを 15 にして上ギリギリから開始
                pong_blocks[i][j].rect = (Rectangle){startX + j*(blockW+spacing), 15 + i*(blockH+spacing), blockW, blockH};
                pong_blocks[i][j].active = true;
                pong_blocks[i][j].color = (j%2==0)? PINK : PURPLE;
            } else pong_blocks[i][j].active = false;
        }
    }
    else if (level == 3) {
        pong_rows = 16.1; pong_cols = 14; 
        pong_ballRadius = 6.0f * globalScale; 
        pong_initialSpeedX = -6.0f * globalScale;
        int blockW = 20 * globalScale;
        int blockH = 23 * globalScale;
        int spacing = 5 * globalScale;
        int startX = screenWidth - (pong_cols * (blockW + spacing)) - (30 * globalScale);
        for (int i=0; i<PONG_MAX_ROWS; i++) for (int j=0; j<PONG_MAX_COLS; j++) {
            if (i<pong_rows && j<pong_cols) {
                pong_blocks[i][j].rect = (Rectangle){startX + j*(blockW+spacing), (30*globalScale) + i*(blockH+spacing), blockW, blockH};
                pong_blocks[i][j].active = true;
                if (j < 2) pong_blocks[i][j].color = RED;
                else if (j < 4) pong_blocks[i][j].color = ORANGE;
                else if (j < 6) pong_blocks[i][j].color = GOLD;
                else if (j < 8) pong_blocks[i][j].color = LIME;
                else if (j < 10) pong_blocks[i][j].color = BLUE;
                else pong_blocks[i][j].color = PURPLE;
            } else pong_blocks[i][j].active = false;
        }
    }
    
    pong_paddle = (Rectangle){ 30 * globalScale, 180 * globalScale, 20 * globalScale, 90 * globalScale };
    pong_ballPos = (Vector2){ 0, 0 }; 
    pong_ballMoving = false;
}

// ---------------------------------------------------------
//  GAME 2: CAVE RUNNER
// ---------------------------------------------------------
#define CR_W 640
#define CR_H 480

// SDL版と同じパラメータ（変更なし）
#define CR_GRAVITY 0.35f
#define CR_JUMP -4.6f
#define CR_SPEED 3.0f
#define CR_SCROLL_START_X (CR_W / 3)
#define CR_WALL_NUM 8
#define CR_WALL_W 60
#define CR_WALL_SPACING 260
#define CR_GAP_H 170
#define CR_SAFE_MARGIN 40
#define CR_MAX_SHIFT 80
#define CR_SPACING_MIN 40
#define CR_SPACING_MAX 240
#define CR_STAR_SIZE 24
#define CR_PLAYER_W 24
#define CR_PLAYER_H 30
#define CR_FIRE_W 16
#define CR_GROUND_Y (CR_H / 2)
#define CR_CLIFF_WIDTH (CR_W / 2 + 50)

typedef struct {
    float x;
    int gap_y;
    bool has_star;
    int star_rel_y;
    bool star_active;
    int jagged_seed[10];
} CR_Wall;

typedef struct {
    float x, y, vy;
} CR_Player;

CR_Player cr_player;
CR_Wall cr_walls[CR_WALL_NUM];
int cr_score = 0;
float cr_distance = 0;
float cr_ground_x = 0;
int cr_ground_seed;

const char* STAR_MAP = "0000010000000001110000000111110001111111111100111111100000111110000011101110001100000110100000000010000000000000000000000";
const char* PLAYER_MAP = "000011110000000011110000000022220000000111111000001111111100011111111110110111111011000111111000000111111000000110011000001100001100011000000110110000000011330000000033333000000333";
const char* FIRE_MAP = "00011000001221000123321012333321123333210123321000122100000110000000000000000000";

int CR_FindRightmostWall() {
    int idx = 0; 
    for (int i = 1; i < CR_WALL_NUM; i++) { 
        if (cr_walls[i].x > cr_walls[idx].x) idx = i; 
    } 
    return idx;
}

void InitRunnerGame() {
    cr_player.x = 50; 
    cr_player.y = CR_GROUND_Y - CR_PLAYER_H; 
    cr_player.vy = 0;
    cr_ground_x = 0;
    cr_score = 0; 
    cr_distance = 0;
    cr_ground_seed = time(NULL);

    for (int i = 0; i < CR_WALL_NUM; i++) {
        cr_walls[i].x = CR_CLIFF_WIDTH + 300 + (i * CR_WALL_SPACING);
        int base;
        if (i == 0) base = GetRandomValue(CR_SAFE_MARGIN, CR_H - CR_GAP_H - CR_SAFE_MARGIN);
        else {
            int prev_top = cr_walls[i-1].gap_y;
            base = GetRandomValue(CR_SAFE_MARGIN, CR_H - CR_GAP_H - CR_SAFE_MARGIN);
            if (base < prev_top - CR_MAX_SHIFT) base = prev_top - CR_MAX_SHIFT;
            if (base > prev_top + CR_MAX_SHIFT) base = prev_top + CR_MAX_SHIFT;
            if (base < CR_SAFE_MARGIN) base = CR_SAFE_MARGIN;
            if (base > CR_H - CR_GAP_H - CR_SAFE_MARGIN) base = CR_H - CR_GAP_H - CR_SAFE_MARGIN;
        }
        cr_walls[i].gap_y = base;
        cr_walls[i].has_star = (GetRandomValue(0, 1) == 0); 
        cr_walls[i].star_active = true;
        cr_walls[i].star_rel_y = CR_GAP_H / 2 - CR_STAR_SIZE / 2 + GetRandomValue(-30, 30);
        for(int k=0; k<10; k++) cr_walls[i].jagged_seed[k] = GetRandomValue(0, 100);
    }
}

void DrawCaveSpike(CR_Wall* w, bool is_top) {
    int start_y = is_top ? 0 : w->gap_y + CR_GAP_H;
    int base_x = (int)w->x;
    int spike_h = is_top ? w->gap_y : CR_H - (w->gap_y + CR_GAP_H);
    
    DrawRectangle(base_x, start_y, CR_WALL_W, spike_h, (Color){80, 50, 20, 255});
    
    int layers = 8; 
    int layer_h = spike_h / layers;
    for(int i=0; i<layers; i++) {
        int current_w = CR_WALL_W * (layers - i) / layers;
        int offset_x = (CR_WALL_W - current_w) / 2;
        int shift = w->jagged_seed[i] % 10 - 5;
        int current_y = is_top ? (start_y + i * layer_h) : (start_y + spike_h - (i+1)*layer_h);
        DrawRectangle(base_x + offset_x + shift, current_y, current_w, layer_h + 2, (Color){120, 80, 40, 255});
    }
}

void DrawTexturedGround() {
    DrawRectangle((int)cr_ground_x, CR_GROUND_Y, CR_CLIFF_WIDTH, CR_H - CR_GROUND_Y, (Color){101, 67, 33, 255});
    srand(cr_ground_seed);
    for(int i=0; i<200; i++) {
        int x = rand() % CR_CLIFF_WIDTH;
        int y = CR_GROUND_Y + rand() % (CR_H - CR_GROUND_Y);
        Rectangle dot = {(int)cr_ground_x + x, y, 4, 4};
        if (dot.x + dot.width > 0 && dot.x < CR_W) {
            DrawRectangleRec(dot, (Color){60, 40, 20, 255});
        }
    }
    srand(time(NULL));
}

void UpdateRunner() {
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_SPACE)) cr_player.vy = CR_JUMP; 
    else cr_player.vy += CR_GRAVITY;
    cr_player.y += cr_player.vy;

    cr_player.x += CR_SPEED;
    if (cr_player.x > CR_SCROLL_START_X) {
        cr_player.x = CR_SCROLL_START_X;
        cr_ground_x -= CR_SPEED;
        for(int i=0; i<CR_WALL_NUM; i++) cr_walls[i].x -= CR_SPEED;
        cr_distance += 0.15f;
    }

    if (cr_player.x < cr_ground_x + CR_CLIFF_WIDTH) {
        if (cr_player.y > CR_GROUND_Y - CR_PLAYER_H) {
            cr_player.y = CR_GROUND_Y - CR_PLAYER_H;
            if (!IsKeyDown(KEY_UP) && !IsKeyDown(KEY_SPACE)) cr_player.vy = 0;
        }
    }

    if (cr_player.y > CR_H + 50) currentScene = SCENE_RUNNER_GAMEOVER;
    if (cr_player.y < 0) cr_player.y = 0;

    Rectangle player_rect = {cr_player.x, cr_player.y, CR_PLAYER_W, CR_PLAYER_H};

    for (int i = 0; i < CR_WALL_NUM; i++) {
        if (cr_walls[i].has_star && cr_walls[i].star_active) {
            Rectangle star_rect = { cr_walls[i].x + (CR_WALL_W - CR_STAR_SIZE)/2, cr_walls[i].gap_y + cr_walls[i].star_rel_y, CR_STAR_SIZE, CR_STAR_SIZE };
            if (CheckCollisionRecs(player_rect, star_rect)) {
                cr_walls[i].star_active = false;
                cr_score += 100;
            }
        }
        
        if (cr_walls[i].x + CR_WALL_W < 0) {
            int prev = CR_FindRightmostWall();
            cr_walls[i].x = cr_walls[prev].x + GetRandomValue(CR_SPACING_MIN, CR_SPACING_MAX);
            
            int prev_top = cr_walls[prev].gap_y;
            int base = GetRandomValue(CR_SAFE_MARGIN, CR_H - CR_GAP_H - CR_SAFE_MARGIN);
            if (base < prev_top - CR_MAX_SHIFT) base = prev_top - CR_MAX_SHIFT;
            if (base > prev_top + CR_MAX_SHIFT) base = prev_top + CR_MAX_SHIFT;
            if (base < CR_SAFE_MARGIN) base = CR_SAFE_MARGIN;
            if (base > CR_H - CR_GAP_H - CR_SAFE_MARGIN) base = CR_H - CR_GAP_H - CR_SAFE_MARGIN;
            cr_walls[i].gap_y = base;
            cr_walls[i].has_star = (GetRandomValue(0, 1) == 0); 
            cr_walls[i].star_active = true;
            cr_walls[i].star_rel_y = CR_GAP_H/2 - CR_STAR_SIZE/2 + GetRandomValue(-30, 30);
            for(int k=0; k<10; k++) cr_walls[i].jagged_seed[k] = GetRandomValue(0, 100);
        }

        Rectangle top = {cr_walls[i].x, 0, CR_WALL_W, cr_walls[i].gap_y};
        Rectangle bot = {cr_walls[i].x, cr_walls[i].gap_y + CR_GAP_H, CR_WALL_W, CR_H};
        if (CheckCollisionRecs(player_rect, top) || CheckCollisionRecs(player_rect, bot)) {
            currentScene = SCENE_RUNNER_GAMEOVER;
        }
    }
}

// ---------------------------------------------------------
//  MAIN
// ---------------------------------------------------------
int main(void)
{
    InitWindow(screenWidth, screenHeight, "    Shin's Game Collection v4");
    SetTargetFPS(60);

    Camera2D runnerCamera = { 0 };
    runnerCamera.zoom = globalScale; 

    while (!WindowShouldClose())
    {
        switch(currentScene) {
            case SCENE_TITLE:
                if (IsKeyPressed(KEY_SPACE)) currentScene = SCENE_SELECT;
                break;
            case SCENE_SELECT:
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    Vector2 mouse = GetMousePosition();
                    if (mouse.y < screenHeight/2) {
                        InitPongLevel(1);
                        currentScene = SCENE_PONG_PLAY;
                    } else {
                        InitRunnerGame();
                        currentScene = SCENE_RUNNER_READY;
                    }
                }
                break;
            
            // PONG
            case SCENE_PONG_PLAY:
                if (IsKeyDown(KEY_UP)) pong_paddle.y -= 7.0f * globalScale;
                if (IsKeyDown(KEY_DOWN)) pong_paddle.y += 7.0f * globalScale;
                if (pong_paddle.y < 0) pong_paddle.y = 0;
                if (pong_paddle.y + pong_paddle.height > screenHeight) pong_paddle.y = screenHeight - pong_paddle.height;

                if (!pong_ballMoving) {
                    pong_ballPos = (Vector2){ pong_paddle.x + (40*globalScale), pong_paddle.y + pong_paddle.height/2 };
                    if (IsKeyPressed(KEY_SPACE)) {
                        pong_ballMoving = true;
                        pong_ballSpeed = (Vector2){ pong_initialSpeedX, (float)GetRandomValue(-40, 40) / 10.0f };
                    }
                } else {
                    pong_ballPos.x += pong_ballSpeed.x;
                    pong_ballPos.y += pong_ballSpeed.y;
                    if (pong_ballPos.y <= pong_ballRadius || pong_ballPos.y >= screenHeight - pong_ballRadius) pong_ballSpeed.y *= -1;
                    if (pong_ballPos.x >= screenWidth - pong_ballRadius) {
                        pong_ballPos.x = screenWidth - pong_ballRadius;
                        pong_ballSpeed.x *= -1;
                    }
                    if (CheckCollisionCircleRec(pong_ballPos, pong_ballRadius, pong_paddle)) {
                        if (pong_ballSpeed.x < 0) {
                            pong_ballPos.x = pong_paddle.x + pong_paddle.width + pong_ballRadius;
                            pong_ballSpeed.x *= -1.02f;
                            float hitPoint = pong_ballPos.y - (pong_paddle.y + pong_paddle.height / 2);
                            pong_ballSpeed.y = (hitPoint / (pong_paddle.height / 2)) * fabsf(pong_ballSpeed.x);
                        }
                    }
                    int active = 0;
                    for(int i=0; i<PONG_MAX_ROWS; i++) for(int j=0; j<PONG_MAX_COLS; j++) {
                        if(pong_blocks[i][j].active) {
                            active++;
                            if (CheckCollisionCircleRec(pong_ballPos, pong_ballRadius, pong_blocks[i][j].rect)) {
                                pong_blocks[i][j].active = false;
                                pong_ballSpeed.x *= -1;
                                goto PongHit;
                            }
                        }
                    }
                    PongHit:;
                    if (active == 0) currentScene = (pong_level < 3) ? SCENE_PONG_CLEAR : SCENE_PONG_ALL_CLEAR;
                    if (pong_ballPos.x < 0) currentScene = SCENE_PONG_GAMEOVER;
                }
                break;
            case SCENE_PONG_CLEAR:
                if (IsKeyPressed(KEY_SPACE)) { InitPongLevel(pong_level + 1); currentScene = SCENE_PONG_PLAY; }
                break;
            case SCENE_PONG_ALL_CLEAR:
                if (IsKeyPressed(KEY_SPACE)) currentScene = SCENE_TITLE;
                break;
            case SCENE_PONG_GAMEOVER:
                if (IsKeyPressed(KEY_SPACE)) { InitPongLevel(pong_level); currentScene = SCENE_PONG_PLAY; }
                if (IsKeyPressed(KEY_M)) currentScene = SCENE_SELECT;
                break;

            // Runner
            case SCENE_RUNNER_READY:
                if (IsKeyPressed(KEY_SPACE)) currentScene = SCENE_RUNNER_PLAY;
                break;
            case SCENE_RUNNER_PLAY:
                UpdateRunner();
                break;
            case SCENE_RUNNER_GAMEOVER:
                if (IsKeyPressed(KEY_SPACE)) { InitRunnerGame(); currentScene = SCENE_RUNNER_READY; }
                if (IsKeyPressed(KEY_M)) currentScene = SCENE_SELECT;
                break;
        }

        // --- DRAW ---
        BeginDrawing();
        ClearBackground(BLACK);

        if (currentScene >= SCENE_RUNNER_READY && currentScene <= SCENE_RUNNER_GAMEOVER) {
            BeginMode2D(runnerCamera);
            
            DrawTexturedGround();
            for (int i = 0; i < CR_WALL_NUM; i++) {
                DrawCaveSpike(&cr_walls[i], true);
                DrawCaveSpike(&cr_walls[i], false);
                if (cr_walls[i].has_star && cr_walls[i].star_active) {
                    DrawPixelArt(STAR_MAP, 11, 11, cr_walls[i].x + (CR_WALL_W - CR_STAR_SIZE)/2, cr_walls[i].gap_y + cr_walls[i].star_rel_y, 2, YELLOW, GOLD, ORANGE);
                }
            }
            if (cr_player.vy < 0) {
                DrawPixelArt(FIRE_MAP, 8, 10, (int)cr_player.x + 4, (int)cr_player.y + 25, 2, RED, ORANGE, YELLOW);
            }
            Color pC1 = {0, 200, 255, 255}; Color pC2 = {255, 200, 150, 255}; Color pC3 = BROWN;
            DrawPixelArt(PLAYER_MAP, 12, 15, (int)cr_player.x, (int)cr_player.y, 2, pC1, pC2, pC3);

            if (currentScene == SCENE_RUNNER_PLAY || currentScene == SCENE_RUNNER_GAMEOVER) {
                DrawText(TextFormat("SCORE: %d", cr_score), CR_W - 200, 20, 20, WHITE);
                DrawText(TextFormat("DIST: %04.0fm", cr_distance), CR_W - 200, 50, 20, WHITE);
            }
            if (currentScene == SCENE_RUNNER_READY) {
                if ((int)(GetTime()*2)%2==0) DrawText("PRESS SPACE", cr_player.x - 20, cr_player.y - 40, 20, WHITE);
            }
            if (currentScene == SCENE_RUNNER_GAMEOVER) {
                DrawRectangle(0,0,CR_W,CR_H,(Color){0,0,0,150});
                DrawText("GAME OVER", 240, 180, 40, RED);
                DrawText("Press SPACE to Retry", 220, 250, 20, WHITE);
                DrawText("Press 'M' to Choose Game", 200, 290, 20, SKYBLUE);
            }

            EndMode2D();
        }
        else {
            switch(currentScene) {
                case SCENE_TITLE:
                    DrawText("   Shin's Game Collection", 100, 250, 40, SKYBLUE);
                    DrawText("PRESS SPACE", 330, 350, 20, WHITE);
                    break;
                case SCENE_SELECT:
                    DrawRectangle(0,0,screenWidth,screenHeight/2, DARKBLUE);
                    DrawText("BLOCK PONG", 300, 120, 30, WHITE);
                    DrawText("(Click Here)", 330, 160, 20, LIGHTGRAY);
                    DrawRectangle(0,screenHeight/2,screenWidth,screenHeight/2, DARKBROWN);
                    DrawText("CAVE RUNNER", 300, 420, 30, GOLD);
                    DrawText("(Click Here)", 330, 460, 20, LIGHTGRAY);
                    DrawLine(0,screenHeight/2,screenWidth,screenHeight/2, WHITE);
                    break;
                case SCENE_PONG_PLAY:
                    DrawRectangleRec(pong_paddle, SKYBLUE);
                    DrawCircleV(pong_ballPos, pong_ballRadius, WHITE);
                    for(int i=0; i<PONG_MAX_ROWS; i++) for(int j=0; j<PONG_MAX_COLS; j++) 
                        if(pong_blocks[i][j].active) DrawRectangleRec(pong_blocks[i][j].rect, pong_blocks[i][j].color);
                    if(!pong_ballMoving) {
                        if (pong_level==1) DrawText("PRESS UP / DOWN to Move", 250, 350, 20, LIME);
                        DrawText("READY? Press SPACE", 300, 300, 20, LIGHTGRAY);
                    }
                    if(pong_level==3) {
                        DrawText("LEVEL 3 (ONI)", 20, 20, 20, RED);
                    } else {
                        DrawText(TextFormat("LEVEL %d", pong_level), 20, 20, 20, DARKGRAY);
                    }
                    break;
                case SCENE_PONG_CLEAR:
                    DrawText("LEVEL CLEAR!", 270, 250, 40, GOLD);
                    DrawText("Press SPACE for Next Level", 270, 320, 20, WHITE);
                    break;
                case SCENE_PONG_GAMEOVER:
                    DrawText("GAME OVER", 290, 200, 40, RED);
                    DrawText("Press SPACE to Retry", 290, 300, 20, WHITE);
                    DrawText("Press 'M' to Choose Game", 275, 340, 20, SKYBLUE);
                    break;
                case SCENE_PONG_ALL_CLEAR:
                    DrawText("ALL CLEARED!", 270, 250, 40, GOLD);
                    DrawText("Press SPACE to Title", 290, 320, 20, WHITE);
                    break;
            }
        }

        EndDrawing();
    }
    CloseWindow();
    return 0;
}