#include "Game_1.h"
#include "InputHandler.h"
#include "Menu.h"
#include "LCD.h"
#include "PWM.h"
#include "Buzzer.h"
#include "stm32l4xx_hal.h"
#include "joystick.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// ===================== 7-Segment Display Pin Definitions (Common Cathode) =====================
#define SEVENSEG_COMMON_ANODE     0  // 0=Common Cathode, 1=Common Anode

#define SEVENSEG_A_GPIO_PORT      GPIOA
#define SEVENSEG_A_GPIO_PIN       GPIO_PIN_10
#define SEVENSEG_B_GPIO_PORT      GPIOB
#define SEVENSEG_B_GPIO_PIN       GPIO_PIN_3
#define SEVENSEG_C_GPIO_PORT      GPIOB
#define SEVENSEG_C_GPIO_PIN       GPIO_PIN_5
#define SEVENSEG_D_GPIO_PORT      GPIOB
#define SEVENSEG_D_GPIO_PIN       GPIO_PIN_4
#define SEVENSEG_E_GPIO_PORT      GPIOC
#define SEVENSEG_E_GPIO_PIN       GPIO_PIN_7
#define SEVENSEG_F_GPIO_PORT      GPIOA
#define SEVENSEG_F_GPIO_PIN       GPIO_PIN_8
#define SEVENSEG_G_GPIO_PORT      GPIOA
#define SEVENSEG_G_GPIO_PIN       GPIO_PIN_9

// Common Cathode 0~9 Segment Code Table (A~G corresponds to bit0~bit6)
static const uint8_t seven_seg_code[] = {
    0x3F, // 0
    0x06, // 1
    0x5B, // 2
    0x4F, // 3
    0x66, // 4
    0x6D, // 5
    0x7D, // 6
    0x07, // 7
    0x7F, // 8
    0x6F  // 9
};

extern ST7789V2_cfg_t cfg0;
extern PWM_cfg_t pwm_cfg;
extern Buzzer_cfg_t buzzer_cfg;
extern Joystick_cfg_t joystick_cfg;
extern Joystick_t joystick_data;

// ===================== Color Index Definitions =====================
#define COLOUR_WHITE        1
#define COLOUR_BLACK        0
#define COLOUR_EXIT         3
#define COLOUR_OBSTACLE     4
#define COLOUR_ITEM         5
#define COLOUR_SPEED        6
#define COLOUR_FULLVIEW     7
#define COLOUR_MOVE_OBST    8
#define COLOUR_TIME_FREEZE  9 
#define COLOUR_SWITCH       10
#define COLOUR_DOOR         11

// ===================== Unified Pixel/MOBA Style Aliases =====================
#define UI_BG               COLOUR_BLACK
#define UI_TEXT             COLOUR_WHITE
#define UI_PLAYER_BODY      COLOUR_OBSTACLE
#define UI_PLAYER_ACCENT    COLOUR_SPEED
#define UI_PLAYER_MAGIC     COLOUR_TIME_FREEZE
#define UI_WALL_BODY        COLOUR_DOOR
#define UI_WALL_EDGE        COLOUR_WHITE
#define UI_FLOOR_DOT        COLOUR_FULLVIEW
#define UI_HAZARD           COLOUR_MOVE_OBST
#define UI_REWARD           COLOUR_ITEM
#define UI_PORTAL           COLOUR_EXIT

// ===================== Game Configuration Macros =====================
#define GAME_FRAME_TIME_MS  20
#define MAZE_BLOCK_SIZE     16
#define PLAYER_SIZE         8

#define MAZE_EASY_SIZE      25
#define MAZE_MID_SIZE       33
#define MAZE_HARD_SIZE      41

#define FULL_VIEW_DURATION_MS 5000
#define TIME_FREEZE_DURATION_MS 5000 
#define SCREEN_CENTER_X     120
#define SCREEN_CENTER_Y     120

#define INIT_SCORE          1000
#define OBSTACLE_PENALTY    200
#define ITEM_SCORE_ADD      300
#define WIN_BASE_SCORE      5000
#define TIME_SCORE_DOWN     50
#define LIFE_SCORE_ADD      500
#define BOOST_DURATION_MS   5000
#define INIT_LIVES          3

#define MAX_MOVE_OBST       15
#define MAX_SWITCH_DOOR     3  

// ===================== Function Declarations =====================
static void WorldToMap(float wx, float wy, int *gx, int *gy);
static bool isWall(float wx, float wy);
static bool isObstacle(float wx, float wy);
static void CheckItem(void);
static void CheckSpeedItem(void);
static void CheckFullViewItem(void);
static void CheckTimeFreezeItem(void); 
static void CheckDoorSwitch(void);     
static bool CheckPlayerHitMoveObst(void);
static void ResetPlayerToStart(void);
static void UpdateMoveObstacle(void);
static void SpawnMoveObstacle(int count, int type);
// 7-Segment Display Function Declarations
static void SevenSeg_Init(void);
static void SevenSeg_DisplayNum(uint8_t num);
static void SevenSeg_Clear(void);

// ===================== Structure Definitions =====================
typedef struct
{
    int x, y;
    int dir;
    int move_type;
    int range;
    int start_x, start_y;
    uint32_t last_move_tick; 
} MoveObstacle;

typedef struct
{
    int switch_x, switch_y;
    int door_x, door_y;
    bool is_triggered;
} DoorSwitch;

typedef struct {
    float world_x, world_y;
    int base_speed;
    int speed_boost;
    uint32_t boost_end;
} Player;

typedef struct {
    int off_x;
    int off_y;
} Camera;

typedef enum {
    DIFF_EASY,
    DIFF_MEDIUM,
    DIFF_HARD
} Difficulty;

typedef struct {
    int mazeW;
    int mazeH;

    uint8_t maze[MAZE_HARD_SIZE][MAZE_HARD_SIZE];
    uint8_t obstacle[MAZE_HARD_SIZE][MAZE_HARD_SIZE];
    uint8_t item[MAZE_HARD_SIZE][MAZE_HARD_SIZE];
    uint8_t speed_item[MAZE_HARD_SIZE][MAZE_HARD_SIZE];
    uint8_t fullview_item[MAZE_HARD_SIZE][MAZE_HARD_SIZE];
    uint8_t time_freeze_item[MAZE_HARD_SIZE][MAZE_HARD_SIZE]; 
    uint8_t is_main_path[MAZE_HARD_SIZE][MAZE_HARD_SIZE];

    MoveObstacle moveObs[MAX_MOVE_OBST];
    int moveObsCnt;
    uint32_t obs_move_interval; 

    DoorSwitch switches[MAX_SWITCH_DOOR]; 
    int switch_cnt;

    Player player;
    Camera cam;
    bool game_win;
    bool game_over;

    bool is_full_view;
    uint32_t full_view_end;
    bool is_time_freeze; 
    uint32_t time_freeze_end; 

    uint8_t lives;
    int32_t score;
    uint32_t start_time;
    uint32_t game_time;
    uint8_t hit_obstacle;
} GameState;

static GameState g_game;

typedef struct {
    uint32_t end_tick;
    uint32_t freq;
    uint16_t vol;
    bool playing;
} BuzzerAsync;
static BuzzerAsync g_buzzer_async;

// ===================== 7-Segment Display Driver Functions =====================
// Initialize 7-segment display GPIO
static void SevenSeg_Init(void)
{
    // Enable GPIO clock
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef gpio_conf = {0};
    gpio_conf.Mode = GPIO_MODE_OUTPUT_PP;
    gpio_conf.Pull = GPIO_NOPULL;
    gpio_conf.Speed = GPIO_SPEED_FREQ_LOW;

    // Initialize all segment pins
    gpio_conf.Pin = SEVENSEG_A_GPIO_PIN | SEVENSEG_F_GPIO_PIN | SEVENSEG_G_GPIO_PIN;
    HAL_GPIO_Init(SEVENSEG_A_GPIO_PORT, &gpio_conf);

    gpio_conf.Pin = SEVENSEG_B_GPIO_PIN | SEVENSEG_C_GPIO_PIN | SEVENSEG_D_GPIO_PIN;
    HAL_GPIO_Init(SEVENSEG_B_GPIO_PORT, &gpio_conf);

    gpio_conf.Pin = SEVENSEG_E_GPIO_PIN;
    HAL_GPIO_Init(SEVENSEG_E_GPIO_PORT, &gpio_conf);

    SevenSeg_Clear(); // Clear initially
}

// Display number 0~9
static void SevenSeg_DisplayNum(uint8_t num)
{
    if(num > 9) return;
    uint8_t code = seven_seg_code[num];

    // Common Cathode: High level = ON, Low level = OFF
    HAL_GPIO_WritePin(SEVENSEG_A_GPIO_PORT, SEVENSEG_A_GPIO_PIN, (code & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_B_GPIO_PORT, SEVENSEG_B_GPIO_PIN, (code & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_C_GPIO_PORT, SEVENSEG_C_GPIO_PIN, (code & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_D_GPIO_PORT, SEVENSEG_D_GPIO_PIN, (code & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_E_GPIO_PORT, SEVENSEG_E_GPIO_PIN, (code & 0x10) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_F_GPIO_PORT, SEVENSEG_F_GPIO_PIN, (code & 0x20) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_G_GPIO_PORT, SEVENSEG_G_GPIO_PIN, (code & 0x40) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

// Clear 7-segment display
static void SevenSeg_Clear(void)
{
    HAL_GPIO_WritePin(SEVENSEG_A_GPIO_PORT, SEVENSEG_A_GPIO_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_B_GPIO_PORT, SEVENSEG_B_GPIO_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_C_GPIO_PORT, SEVENSEG_C_GPIO_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_D_GPIO_PORT, SEVENSEG_D_GPIO_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_E_GPIO_PORT, SEVENSEG_E_GPIO_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_F_GPIO_PORT, SEVENSEG_F_GPIO_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(SEVENSEG_G_GPIO_PORT, SEVENSEG_G_GPIO_PIN, GPIO_PIN_RESET);
}

// ===================== Non-blocking Buzzer Functions =====================
static void Buzzer_AsyncStart(uint32_t freq, uint16_t vol, uint16_t duration_ms)
{
    buzzer_tone(&buzzer_cfg, freq, vol);
    g_buzzer_async.freq = freq;
    g_buzzer_async.vol = vol;
    g_buzzer_async.end_tick = HAL_GetTick() + duration_ms;
    g_buzzer_async.playing = true;
}

static void Buzzer_AsyncUpdate(void)
{
    if(g_buzzer_async.playing && HAL_GetTick() >= g_buzzer_async.end_tick)
    {
        buzzer_off(&buzzer_cfg);
        g_buzzer_async.playing = false;
    }
}

// ===================== Buzzer Sound Effects =====================
static void buzzer_item(void) { 
    buzzer_note(&buzzer_cfg, NOTE_B5, 90); HAL_Delay(35); 
    buzzer_note(&buzzer_cfg, NOTE_E6, 100); HAL_Delay(50); 
    buzzer_off(&buzzer_cfg); 
}

static void buzzer_speed(void) { 
    buzzer_note(&buzzer_cfg, NOTE_C6, 80); HAL_Delay(35);
    buzzer_note(&buzzer_cfg, NOTE_E6, 80); HAL_Delay(35);
    buzzer_note(&buzzer_cfg, NOTE_G6, 100); HAL_Delay(50);
    buzzer_off(&buzzer_cfg);
}

static void buzzer_hit(void) { 
    buzzer_note(&buzzer_cfg, NOTE_G4, 100); HAL_Delay(60);
    buzzer_note(&buzzer_cfg, NOTE_D4, 100); HAL_Delay(80);
    buzzer_off(&buzzer_cfg);
}

static void buzzer_fullview(void) { 
    buzzer_note(&buzzer_cfg, NOTE_D6, 80); HAL_Delay(40);
    buzzer_note(&buzzer_cfg, NOTE_G6, 100); HAL_Delay(60);
    buzzer_off(&buzzer_cfg);
}

static void buzzer_timefreeze(void) { 
    buzzer_note(&buzzer_cfg, NOTE_C7, 100); HAL_Delay(80);
    buzzer_off(&buzzer_cfg);
}

static void buzzer_switch(void) { 
    buzzer_note(&buzzer_cfg, NOTE_F6, 80); HAL_Delay(40);
    buzzer_note(&buzzer_cfg, NOTE_A6, 100); HAL_Delay(50);
    buzzer_off(&buzzer_cfg);
}

static void buzzer_win_sequence(void) {
    buzzer_note(&buzzer_cfg, NOTE_G5, 80); HAL_Delay(80);
    buzzer_note(&buzzer_cfg, NOTE_C6, 80); HAL_Delay(80);
    buzzer_note(&buzzer_cfg, NOTE_E6, 80); HAL_Delay(80);
    buzzer_note(&buzzer_cfg, NOTE_G6, 80); HAL_Delay(80);
    buzzer_note(&buzzer_cfg, NOTE_C7, 100); HAL_Delay(150);
    buzzer_off(&buzzer_cfg);
}

static void buzzer_fail_sequence(void) {
    // Classic three descending notes, rhythm gets slower
    buzzer_note(&buzzer_cfg, NOTE_E5, 100); HAL_Delay(100);
    buzzer_note(&buzzer_cfg, NOTE_DS5, 100); HAL_Delay(100);
    buzzer_note(&buzzer_cfg, NOTE_D5, 100); HAL_Delay(200);
    // Final long bass note for funny failure effect
    buzzer_note(&buzzer_cfg, NOTE_C5, 100); HAL_Delay(400);
    
    buzzer_off(&buzzer_cfg); // Must turn off, otherwise the last note keeps playing
}

// ===================== DFS Path Search =====================
static bool FindPath(int x, int y, int ex, int ey, bool visited[MAZE_HARD_SIZE][MAZE_HARD_SIZE])
{
    if (x == ex && y == ey) {
        g_game.is_main_path[y][x] = 1;
        return true;
    }
    visited[y][x] = true;
    int dirs[4][2] = {{0,1}, {0,-1}, {1,0}, {-1,0}};

    for (int i = 0; i < 4; i++) {
        int nx = x + dirs[i][0];
        int ny = y + dirs[i][1];
        if (nx >= 0 && nx < g_game.mazeW && ny >=0 && ny < g_game.mazeH
            && g_game.maze[ny][nx]==0 && !visited[ny][nx])
        {
            if (FindPath(nx, ny, ex, ey, visited)) {
                g_game.is_main_path[y][x] = 1;
                return true;
            }
        }
    }
    return false;
}

// ===================== Prim Algorithm Maze Generation =====================
static void GenerateMaze_Iter(int startX, int startY)
{
    int w = g_game.mazeW;
    int h = g_game.mazeH;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            g_game.maze[y][x] = 1;
        }
    }

    typedef struct {
        int x, y, dir;
    } Wall;
    Wall wallList[MAZE_HARD_SIZE * MAZE_HARD_SIZE * 4];
    int wallCount = 0;
    g_game.maze[startY][startX] = 0;

    int dirs[4][2] = {{0,1}, {1,0}, {0,-1}, {-1,0}};
    for (int i = 0; i < 4; i++) {
        int nx = startX + dirs[i][0];
        int ny = startY + dirs[i][1];
        if (nx > 0 && nx < w-1 && ny > 0 && ny < h-1) {
            wallList[wallCount++] = (Wall){nx, ny, i};
        }
    }

    while (wallCount > 0) {
        int r = rand() % wallCount;
        Wall wn = wallList[r];
        wallList[r] = wallList[--wallCount];

        int cx = wn.x + dirs[wn.dir][0];
        int cy = wn.y + dirs[wn.dir][1];

        if (g_game.maze[wn.y][wn.x] == 1 && cx > 0 && cx < w-1 && cy > 0 && cy < h-1 && g_game.maze[cy][cx] == 1) {
            g_game.maze[wn.y][wn.x] = 0;
            g_game.maze[cy][cx] = 0;

            for (int i = 0; i < 4; i++) {
                int nx = cx + dirs[i][0];
                int ny = cy + dirs[i][1];
                if (nx > 0 && nx < w-1 && ny > 0 && ny < h-1 && g_game.maze[ny][nx] == 1) {
                    wallList[wallCount++] = (Wall){nx, ny, i};
                }
            }
        }
    }

    g_game.maze[1][1] = 0;
    g_game.maze[h-2][w-2] = 0;
}

// ===================== Moving Obstacle Spawn =====================
static void SpawnMoveObstacle(int count, int type)
{
    int w = g_game.mazeW;
    int h = g_game.mazeH;
    g_game.moveObsCnt = 0;

    for(int k=0; k<count; k++)
    {
        if(g_game.moveObsCnt >= MAX_MOVE_OBST) break;

        int attempts = 0;
        int gx, gy;
        while(attempts < 500)
        {
            attempts++;
            gx = 3 + rand()%(w-6);
            gy = 3 + rand()%(h-6);

            if(g_game.maze[gy][gx]==0 && !g_game.is_main_path[gy][gx]
               && !((gx==1&&gy==1)||(gx==w-2&&gy==h-2)))
            {
                break;
            }
        }

        MoveObstacle *p = &g_game.moveObs[g_game.moveObsCnt];
        p->x = gx;
        p->y = gy;
        p->start_x = gx;
        p->start_y = gy;
        p->move_type = type;
        p->dir = (rand()%2) ? 1 : -1;
        p->range = 3 + rand()%3;
        p->last_move_tick = 0; 
        g_game.moveObsCnt++;
    }
}

// ===================== Update Moving Obstacles =====================
static void UpdateMoveObstacle(void)
{
    if(g_game.is_time_freeze) return;

    int w = g_game.mazeW;
    int h = g_game.mazeH;
    uint32_t now = HAL_GetTick();

    for(int i=0; i<g_game.moveObsCnt; i++)
    {
        MoveObstacle *p = &g_game.moveObs[i];

        if(now - p->last_move_tick < g_game.obs_move_interval) continue;
        p->last_move_tick = now;

        if(p->move_type == 0)
        {
            p->x += p->dir;
            if(p->x > p->start_x + p->range || p->x < p->start_x - p->range
               || g_game.maze[p->y][p->x] == 1)
            {
                p->dir *= -1;
                p->x += p->dir * 2;
            }
        }
        else
        {
            p->y += p->dir;
            if(p->y > p->start_y + p->range || p->y < p->start_y - p->range
               || g_game.maze[p->y][p->x] == 1)
            {
                p->dir *= -1;
                p->y += p->dir * 2;
            }
        }
    }
}

// Check if player collides with moving obstacles
static bool CheckPlayerHitMoveObst(void)
{
    int pgx, pgy;
    WorldToMap(g_game.player.world_x, g_game.player.world_y, &pgx, &pgy);

    for(int i=0; i<g_game.moveObsCnt; i++)
    {
        int ox = g_game.moveObs[i].x;
        int oy = g_game.moveObs[i].y;
        if(pgx == ox && pgy == oy)
        {
            return true;
        }
    }
    return false;
}

// ===================== Maze Initialization =====================
static void InitSafeMaze(int obs_count, int item_count, int speed_count, int fullview_cnt, int timefreeze_cnt, int switch_cnt, int move_cnt_h, int move_cnt_v)
{
    int w = g_game.mazeW;
    int h = g_game.mazeH;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            g_game.obstacle[y][x] = 0;
            g_game.item[y][x] = 0;
            g_game.speed_item[y][x] = 0;
            g_game.fullview_item[y][x] = 0;
            g_game.time_freeze_item[y][x] = 0; 
            g_game.is_main_path[y][x] = 0;
        }
    }
    srand(HAL_GetTick());

    GenerateMaze_Iter(1, 1);
    bool visited[MAZE_HARD_SIZE][MAZE_HARD_SIZE] = {false};
    FindPath(1, 1, w-2, h-2, visited);

    g_game.switch_cnt = 0;
    for(int i=0; i<switch_cnt && g_game.switch_cnt < MAX_SWITCH_DOOR; i++) {
        int attempts = 0;
        int sx, sy, dx, dy;
        while(attempts < 300) {
            attempts++;
            sx = 5 + rand()%(w-10);
            sy = 5 + rand()%(h-10);
            dx = sx + (rand()%5 - 2);
            dy = sy + (rand()%5 - 2);
            
            if(g_game.is_main_path[sy][sx] && g_game.maze[sy][sx]==0 && 
               dx>0 && dx<w-1 && dy>0 && dy<h-1 && g_game.maze[dy][dx]==1) {
                g_game.switches[g_game.switch_cnt].switch_x = sx;
                g_game.switches[g_game.switch_cnt].switch_y = sy;
                g_game.switches[g_game.switch_cnt].door_x = dx;
                g_game.switches[g_game.switch_cnt].door_y = dy;
                g_game.switches[g_game.switch_cnt].is_triggered = false;
                g_game.switch_cnt++;
                break;
            }
        }
    }

    int placed = 0, attempts = 0;
    while (placed < obs_count && attempts < 800) {
        attempts++;
        int gx = 1 + rand()%(w-2);
        int gy = 1 + rand()%(h-2);
        if (g_game.maze[gy][gx]==0 && g_game.is_main_path[gy][gx]==0) {
            if(!((gx==1&&gy==1)||(gx==w-2&&gy==h-2))) {
                g_game.obstacle[gy][gx] = 1;
                placed++;
            }
        }
    }

    placed = 0, attempts = 0;
    while (placed < item_count && attempts < 800) {
        attempts++;
        int gx = 1+rand()%(w-2);
        int gy = 1+rand()%(h-2);
        if(g_game.maze[gy][gx]==0 && !g_game.obstacle[gy][gx] && g_game.is_main_path[gy][gx]) {
            g_game.item[gy][gx] = 1;
            placed++;
        }
    }

    placed = 0, attempts = 0;
    while (placed < speed_count && attempts < 800) {
        attempts++;
        int gx = 1+rand()%(w-2);
        int gy = 1+rand()%(h-2);
        if(g_game.maze[gy][gx]==0 && !g_game.obstacle[gy][gx] && g_game.is_main_path[gy][gx]) {
            g_game.speed_item[gy][gx] = 1;
            placed++;
        }
    }

    placed = 0, attempts = 0;
    while (placed < fullview_cnt && attempts < 800) {
        attempts++;
        int gx = 1+rand()%(w-2);
        int gy = 1+rand()%(h-2);
        if(g_game.maze[gy][gx]==0 && !g_game.obstacle[gy][gx]
           && !g_game.item[gy][gx] && !g_game.speed_item[gy][gx]
           && g_game.is_main_path[gy][gx])
        {
            g_game.fullview_item[gy][gx] = 1;
            placed++;
        }
    }

    placed = 0, attempts = 0;
    while (placed < timefreeze_cnt && attempts < 800) {
        attempts++;
        int gx = 1+rand()%(w-2);
        int gy = 1+rand()%(h-2);
        if(g_game.maze[gy][gx]==0 && !g_game.obstacle[gy][gx]
           && !g_game.item[gy][gx] && !g_game.speed_item[gy][gx]
           && !g_game.fullview_item[gy][gx] && g_game.is_main_path[gy][gx])
        {
            g_game.time_freeze_item[gy][gx] = 1;
            placed++;
        }
    }

    SpawnMoveObstacle(move_cnt_h, 0);
    SpawnMoveObstacle(move_cnt_v, 1);
}

// ===================== Coordinate Conversion & Collision Detection =====================
// Convert world coordinates to maze grid coordinates
static void WorldToMap(float wx, float wy, int *gx, int *gy)
{
    *gx = (int)(wx / MAZE_BLOCK_SIZE);
    *gy = (int)(wy / MAZE_BLOCK_SIZE);
}

// Check if the position is a wall/closed door
static bool isWall(float wx, float wy)
{
    int gx, gy;
    WorldToMap(wx, wy, &gx, &gy);
    if (gx <0 || gx >= g_game.mazeW || gy <0 || gy >= g_game.mazeH) return true;
    
    for(int i=0; i<g_game.switch_cnt; i++) {
        if(!g_game.switches[i].is_triggered && 
           gx == g_game.switches[i].door_x && gy == g_game.switches[i].door_y) {
            return true;
        }
    }
    
    return g_game.maze[gy][gx] == 1;
}

// Check if the position is a static obstacle
static bool isObstacle(float wx, float wy)
{
    int gx, gy;
    WorldToMap(wx, wy, &gx, &gy);
    if (gx <0 || gx >= g_game.mazeW || gy <0 || gy >= g_game.mazeH) return false;
    return g_game.obstacle[gy][gx] == 1;
}

// ===================== Item Collision Check =====================
// Check score item collision
static void CheckItem(void)
{
    int gx, gy;
    WorldToMap(g_game.player.world_x, g_game.player.world_y, &gx, &gy);
    if(gx >=0 && gx < g_game.mazeW && gy >=0 && gy < g_game.mazeH) {
        if(g_game.item[gy][gx]) {
            g_game.item[gy][gx] = 0;
            g_game.score += ITEM_SCORE_ADD;
            buzzer_item();
        }
    }
}

// Check speed boost item collision
static void CheckSpeedItem(void)
{
    int gx, gy;
    WorldToMap(g_game.player.world_x, g_game.player.world_y, &gx, &gy);
    if(gx >=0 && gx < g_game.mazeW && gy >=0 && gy < g_game.mazeH) {
        if(g_game.speed_item[gy][gx]) {
            g_game.speed_item[gy][gx] = 0;
            g_game.player.speed_boost = 2;
            g_game.player.boost_end = HAL_GetTick() + BOOST_DURATION_MS;
            buzzer_speed();
        }
    }
}

// Check full view item collision
static void CheckFullViewItem(void)
{
    int gx, gy;
    WorldToMap(g_game.player.world_x, g_game.player.world_y, &gx, &gy);
    if(gx >=0 && gx < g_game.mazeW && gy >=0 && gy < g_game.mazeH) {
        if(g_game.fullview_item[gy][gx]) {
            g_game.fullview_item[gy][gx] = 0;
            g_game.is_full_view = true;
            g_game.full_view_end = HAL_GetTick() + FULL_VIEW_DURATION_MS;
            buzzer_fullview();
        }
    }
}

// Check time freeze item collision
static void CheckTimeFreezeItem(void)
{
    int gx, gy;
    WorldToMap(g_game.player.world_x, g_game.player.world_y, &gx, &gy);
    if(gx >=0 && gx < g_game.mazeW && gy >=0 && gy < g_game.mazeH) {
        if(g_game.time_freeze_item[gy][gx]) {
            g_game.time_freeze_item[gy][gx] = 0;
            g_game.is_time_freeze = true;
            g_game.time_freeze_end = HAL_GetTick() + TIME_FREEZE_DURATION_MS;
            buzzer_timefreeze();
        }
    }
}

// Check door switch trigger
static void CheckDoorSwitch(void)
{
    int gx, gy;
    WorldToMap(g_game.player.world_x, g_game.player.world_y, &gx, &gy);
    for(int i=0; i<g_game.switch_cnt; i++) {
        if(!g_game.switches[i].is_triggered && 
           gx == g_game.switches[i].switch_x && gy == g_game.switches[i].switch_y) {
            g_game.switches[i].is_triggered = true;
            g_game.maze[g_game.switches[i].door_y][g_game.switches[i].door_x] = 0; 
            buzzer_switch();
        }
    }
}

// Reset player to starting position after collision
static void ResetPlayerToStart(void)
{
    g_game.player.world_x = 1 * MAZE_BLOCK_SIZE + 4;
    g_game.player.world_y = 1 * MAZE_BLOCK_SIZE + 4;

    g_game.lives--;
    g_game.score -= OBSTACLE_PENALTY;
    if(g_game.score < 0) g_game.score = 0;
    g_game.hit_obstacle = 1;

    // Centered popup: BE CAREFUL
    LCD_Draw_Rect(50, 100, 140, 40, COLOUR_BLACK, 1);    // Black background frame
    LCD_Draw_Rect(50, 100, 140, 40, COLOUR_WHITE, 0);    // White border
    LCD_printString("BE CAREFUL", 62, 112, COLOUR_WHITE, 2);

    LCD_Refresh(&cfg0);
    HAL_Delay(250);  // Short pause for reminder

    buzzer_hit();

    if(g_game.lives == 0) {
        g_game.game_over = true;
    }
}

// ===================== Rendering Functions =====================
static void drawTinySpark(int x, int y, uint8_t colour)
{
    LCD_Set_Pixel(x, y - 1, colour);
    LCD_Set_Pixel(x - 1, y, colour);
    LCD_Set_Pixel(x, y, colour);
    LCD_Set_Pixel(x + 1, y, colour);
    LCD_Set_Pixel(x, y + 1, colour);
}

static void drawFloorTile(int sx, int sy, int gx, int gy)
{
    if (((gx + gy) & 3) == 0) {
        LCD_Set_Pixel(sx + 3, sy + 12, UI_FLOOR_DOT);
    }
    if (((gx * 2 + gy) & 7) == 0) {
        LCD_Set_Pixel(sx + 12, sy + 4, UI_FLOOR_DOT);
    }
}

static void drawWall(int x, int y)
{
    int sx = x * MAZE_BLOCK_SIZE - g_game.cam.off_x;
    int sy = y * MAZE_BLOCK_SIZE - g_game.cam.off_y;

    if (g_game.maze[y][x] == 1) {
        LCD_Draw_Rect(sx + 1, sy + 1, MAZE_BLOCK_SIZE - 2, MAZE_BLOCK_SIZE - 2, UI_WALL_BODY, 1);
        LCD_Draw_Rect(sx + 1, sy + 1, MAZE_BLOCK_SIZE - 2, MAZE_BLOCK_SIZE - 2, UI_WALL_EDGE, 0);
        LCD_Draw_Line(sx + 3, sy + 5, sx + 12, sy + 5, UI_WALL_EDGE);
        LCD_Draw_Line(sx + 4, sy + 10, sx + 13, sy + 10, UI_WALL_EDGE);
        if (((x + y) & 1) == 0) LCD_Set_Pixel(sx + 4, sy + 3, UI_TEXT);
    } else {
        drawFloorTile(sx, sy, x, y);
    }
}

static void drawObstacle(int x, int y)
{
    if (g_game.obstacle[y][x]) {
        int sx = x * MAZE_BLOCK_SIZE - g_game.cam.off_x;
        int sy = y * MAZE_BLOCK_SIZE - g_game.cam.off_y;
        LCD_Draw_Rect(sx + 3, sy + 5, 10, 8, UI_HAZARD, 1);
        LCD_Draw_Rect(sx + 3, sy + 5, 10, 8, UI_TEXT, 0);
        LCD_Draw_Line(sx + 4, sy + 5, sx + 8, sy + 1, UI_TEXT);
        LCD_Draw_Line(sx + 12, sy + 5, sx + 8, sy + 1, UI_TEXT);
        LCD_Set_Pixel(sx + 6, sy + 8, UI_TEXT);
        LCD_Set_Pixel(sx + 10, sy + 8, UI_TEXT);
    }
}

static void drawMoveObstacle(int x, int y)
{
    int sx = x * MAZE_BLOCK_SIZE - g_game.cam.off_x;
    int sy = y * MAZE_BLOCK_SIZE - g_game.cam.off_y;
    uint8_t body = g_game.is_time_freeze ? COLOUR_FULLVIEW : UI_HAZARD;

    LCD_Draw_Rect(sx + 3, sy + 3, 10, 10, body, 1);
    LCD_Draw_Rect(sx + 3, sy + 3, 10, 10, UI_TEXT, 0);
    LCD_Set_Pixel(sx + 6, sy + 7, UI_TEXT);
    LCD_Set_Pixel(sx + 10, sy + 7, UI_TEXT);
    LCD_Draw_Line(sx + 4, sy + 12, sx + 6, sy + 14, UI_TEXT);
    LCD_Draw_Line(sx + 12, sy + 12, sx + 10, sy + 14, UI_TEXT);
}

static void drawItem(int x, int y)
{
    if(g_game.item[y][x]) {
        int sx = x*MAZE_BLOCK_SIZE - g_game.cam.off_x;
        int sy = y*MAZE_BLOCK_SIZE - g_game.cam.off_y;
        LCD_Draw_Rect(sx + 5, sy + 5, 6, 6, UI_REWARD, 1);
        LCD_Draw_Rect(sx + 5, sy + 5, 6, 6, UI_TEXT, 0);
        drawTinySpark(sx + 8, sy + 8, UI_TEXT);
    }
}

static void drawSpeedItem(int x, int y)
{
    if(g_game.speed_item[y][x]) {
        int sx = x*MAZE_BLOCK_SIZE - g_game.cam.off_x;
        int sy = y*MAZE_BLOCK_SIZE - g_game.cam.off_y;
        LCD_Draw_Rect(sx + 3, sy + 3, 10, 10, UI_PLAYER_ACCENT, 1);
        LCD_Draw_Rect(sx + 3, sy + 3, 10, 10, UI_TEXT, 0);
        LCD_Draw_Line(sx + 10, sy + 4, sx + 6, sy + 8, UI_TEXT);
        LCD_Draw_Line(sx + 6, sy + 8, sx + 10, sy + 8, UI_TEXT);
        LCD_Draw_Line(sx + 10, sy + 8, sx + 6, sy + 13, UI_TEXT);
    }
}

static void drawFullViewItem(int x, int y)
{
    if(g_game.fullview_item[y][x]) {
        int sx = x*MAZE_BLOCK_SIZE - g_game.cam.off_x;
        int sy = y*MAZE_BLOCK_SIZE - g_game.cam.off_y;
        LCD_Draw_Rect(sx + 2, sy + 5, 12, 6, COLOUR_FULLVIEW, 1);
        LCD_Draw_Rect(sx + 2, sy + 5, 12, 6, UI_TEXT, 0);
        LCD_Draw_Rect(sx + 6, sy + 6, 4, 4, UI_TEXT, 1);
        LCD_Set_Pixel(sx + 8, sy + 8, UI_BG);
    }
}

static void drawTimeFreezeItem(int x, int y)
{
    if(g_game.time_freeze_item[y][x]) {
        int sx = x*MAZE_BLOCK_SIZE - g_game.cam.off_x;
        int sy = y*MAZE_BLOCK_SIZE - g_game.cam.off_y;
        LCD_Draw_Rect(sx + 3, sy + 3, 10, 10, UI_PLAYER_MAGIC, 1);
        LCD_Draw_Rect(sx + 3, sy + 3, 10, 10, UI_TEXT, 0);
        LCD_Draw_Line(sx + 8, sy + 4, sx + 8, sy + 12, UI_TEXT);
        LCD_Draw_Line(sx + 4, sy + 8, sx + 12, sy + 8, UI_TEXT);
        LCD_Draw_Line(sx + 5, sy + 5, sx + 11, sy + 11, UI_TEXT);
        LCD_Draw_Line(sx + 11, sy + 5, sx + 5, sy + 11, UI_TEXT);
    }
}

static void drawSwitchAndDoor(void)
{
    for(int i=0; i<g_game.switch_cnt; i++) {
        if(!g_game.switches[i].is_triggered) {
            int sx = g_game.switches[i].switch_x * MAZE_BLOCK_SIZE - g_game.cam.off_x;
            int sy = g_game.switches[i].switch_y * MAZE_BLOCK_SIZE - g_game.cam.off_y;
            LCD_Draw_Rect(sx + 4, sy + 5, 8, 7, COLOUR_SWITCH, 1);
            LCD_Draw_Rect(sx + 4, sy + 5, 8, 7, UI_TEXT, 0);
            LCD_Draw_Line(sx + 7, sy + 5, sx + 10, sy + 2, UI_TEXT);
            LCD_Set_Pixel(sx + 8, sy + 8, UI_TEXT);
        }
        if(!g_game.switches[i].is_triggered) {
            int dx = g_game.switches[i].door_x * MAZE_BLOCK_SIZE - g_game.cam.off_x;
            int dy = g_game.switches[i].door_y * MAZE_BLOCK_SIZE - g_game.cam.off_y;
            LCD_Draw_Rect(dx + 2, dy + 1, MAZE_BLOCK_SIZE - 4, MAZE_BLOCK_SIZE - 2, COLOUR_DOOR, 1);
            LCD_Draw_Rect(dx + 2, dy + 1, MAZE_BLOCK_SIZE - 4, MAZE_BLOCK_SIZE - 2, UI_TEXT, 0);
            LCD_Draw_Line(dx + 8, dy + 2, dx + 8, dy + 14, UI_TEXT);
            LCD_Set_Pixel(dx + 11, dy + 8, UI_TEXT);
        }
    }
}

static void drawExit(int gx, int gy)
{
    int sx = gx * MAZE_BLOCK_SIZE - g_game.cam.off_x;
    int sy = gy * MAZE_BLOCK_SIZE - g_game.cam.off_y;
    LCD_Draw_Rect(sx + 2, sy + 2, MAZE_BLOCK_SIZE - 4, MAZE_BLOCK_SIZE - 4, UI_PORTAL, 1);
    LCD_Draw_Rect(sx + 2, sy + 2, MAZE_BLOCK_SIZE - 4, MAZE_BLOCK_SIZE - 4, UI_TEXT, 0);
    LCD_Draw_Line(sx + 8, sy + 3, sx + 13, sy + 8, UI_TEXT);
    LCD_Draw_Line(sx + 13, sy + 8, sx + 8, sy + 13, UI_TEXT);
    LCD_Draw_Line(sx + 8, sy + 13, sx + 3, sy + 8, UI_TEXT);
    LCD_Draw_Line(sx + 3, sy + 8, sx + 8, sy + 3, UI_TEXT);
    LCD_Draw_Rect(sx + 6, sy + 6, 4, 4, UI_TEXT, 1);
}

static void drawPlayerHero(int cx, int cy, Direction dir)
{
    uint32_t now = HAL_GetTick();
    uint8_t step = (uint8_t)((now / 180U) & 1U);
    uint8_t body = g_game.is_time_freeze ? UI_PLAYER_MAGIC : UI_PLAYER_BODY;
    uint8_t accent = (g_game.player.speed_boost > 0) ? UI_PLAYER_ACCENT : UI_REWARD;
    int foot_lift = step ? 1 : 0;

    if(g_game.player.speed_boost > 0) {
        LCD_Draw_Rect(cx - 8, cy - 9, 16, 20, UI_PLAYER_ACCENT, 0);
        LCD_Set_Pixel(cx - 10, cy + 1, UI_PLAYER_ACCENT);
        LCD_Set_Pixel(cx + 10, cy + 1, UI_PLAYER_ACCENT);
    }
    if(g_game.is_time_freeze) {
        LCD_Draw_Rect(cx - 9, cy - 10, 18, 22, UI_PLAYER_MAGIC, 0);
        drawTinySpark(cx - 10, cy - 3, UI_TEXT);
        drawTinySpark(cx + 10, cy + 6, UI_TEXT);
    }

    LCD_Draw_Rect(cx - 4, cy - 10, 8, 6, UI_TEXT, 1);       
    LCD_Draw_Rect(cx - 5, cy - 12, 10, 3, accent, 1);        
    LCD_Set_Pixel(cx - 2, cy - 8, UI_BG);
    LCD_Set_Pixel(cx + 2, cy - 8, UI_BG);

    LCD_Draw_Rect(cx - 5, cy - 4, 10, 9, body, 1);           
    LCD_Draw_Rect(cx - 5, cy - 4, 10, 9, UI_TEXT, 0);
    LCD_Draw_Line(cx - 4, cy + 1, cx + 4, cy + 1, accent);   
    LCD_Draw_Rect(cx - 2, cy - 2, 4, 4, accent, 1);          

    if(dir == W || dir == NW || dir == SW) {
        LCD_Draw_Rect(cx - 9, cy - 3, 4, 7, body, 1);
        LCD_Draw_Line(cx - 10, cy - 5, cx - 14, cy - 8, accent);
    } else if(dir == E || dir == NE || dir == SE) {
        LCD_Draw_Rect(cx + 5, cy - 3, 4, 7, body, 1);
        LCD_Draw_Line(cx + 10, cy - 5, cx + 14, cy - 8, accent);
    } else if(dir == N) {
        LCD_Draw_Rect(cx - 8, cy - 5, 3, 6, body, 1);
        LCD_Draw_Rect(cx + 5, cy - 5, 3, 6, body, 1);
        LCD_Draw_Line(cx, cy - 13, cx, cy - 17, accent);
    } else {
        LCD_Draw_Rect(cx - 8, cy - 2, 3, 7, body, 1);
        LCD_Draw_Rect(cx + 5, cy - 2, 3, 7, body, 1);
        LCD_Draw_Line(cx + 7, cy + 2, cx + 12, cy + 6, accent);
    }

    LCD_Draw_Rect(cx - 4, cy + 5, 3, 5 + foot_lift, UI_TEXT, 1);
    LCD_Draw_Rect(cx + 1, cy + 5 + foot_lift, 3, 5, UI_TEXT, 1);
}

// Optimization: Pass radius squared (r_sq) to avoid repeated calculations
static bool InFog(int wx, int wy, int mx, int my, int r_sq)
{
    int dx = wx - mx;
    int dy = wy - my;
    return (dx*dx + dy*dy) <= r_sq;
}

// ===================== Main Game Logic =====================
static void RunGameLogic(Difficulty diff)
{
    int obs, item_cnt, speed_cnt, fog_r, fullview_cnt, timefreeze_cnt, switch_door_cnt;
    int move_h = 0, move_v = 0;

    if(diff == DIFF_EASY) {
        g_game.mazeW = MAZE_EASY_SIZE;
        g_game.mazeH = MAZE_EASY_SIZE;
        obs = 0; item_cnt = 5; speed_cnt = 2; fog_r = 999; fullview_cnt = 0; timefreeze_cnt = 0; switch_door_cnt = 0;
        move_h = 0; move_v = 0;
        g_game.player.base_speed = 5;
        g_game.obs_move_interval = 120; 
    } else if(diff == DIFF_MEDIUM) {
        g_game.mazeW = MAZE_MID_SIZE;
        g_game.mazeH = MAZE_MID_SIZE;
        obs = 20; item_cnt = 4; speed_cnt = 1; fog_r = 80; fullview_cnt = 0; timefreeze_cnt = 2; switch_door_cnt = 2;
        move_h = 3; move_v = 2; 
        g_game.player.base_speed = 5;
        g_game.obs_move_interval = 90; 
    } else {
        g_game.mazeW = MAZE_HARD_SIZE;
        g_game.mazeH = MAZE_HARD_SIZE;
        obs = 45; item_cnt = 2; speed_cnt = 0; fog_r = 65; fullview_cnt = 2; timefreeze_cnt = 1; switch_door_cnt = 1;
        move_h = 6; move_v = 4;
        g_game.player.base_speed = 5;
        g_game.obs_move_interval = 60; 
    }

    // Optimization: Pre-calculate fog radius squared to avoid high-frequency calculations in loop
    int fog_r_sq = fog_r * fog_r;

    InitSafeMaze(obs, item_cnt, speed_cnt, fullview_cnt, timefreeze_cnt, switch_door_cnt, move_h, move_v);

    g_game.player.world_x = 1.0f * MAZE_BLOCK_SIZE + 4;
    g_game.player.world_y = 1.0f * MAZE_BLOCK_SIZE + 4;
    g_game.player.speed_boost = 0;
    g_game.player.boost_end = 0;

    g_game.game_win = false;
    g_game.game_over = false;
    g_game.is_full_view = false;
    g_game.full_view_end = 0;
    g_game.is_time_freeze = false; 
    g_game.time_freeze_end = 0; 
    g_game.score = INIT_SCORE;
    g_game.lives = INIT_LIVES;
    g_game.start_time = HAL_GetTick();
    g_game.hit_obstacle = 0;

    int egx = g_game.mazeW - 2;
    int egy = g_game.mazeH - 2;

    while (1) {
        uint32_t s = HAL_GetTick();
        Input_Read();
        Joystick_Read(&joystick_cfg, &joystick_data);
        UserInput input = Joystick_GetInput(&joystick_data);

        Buzzer_AsyncUpdate();
        UpdateMoveObstacle();

        if(g_game.is_full_view && HAL_GetTick() >= g_game.full_view_end)
            g_game.is_full_view = false;
        
        if(g_game.is_time_freeze && HAL_GetTick() >= g_game.time_freeze_end)
            g_game.is_time_freeze = false;

        if (current_input.btn3_pressed) {
            buzzer_off(&buzzer_cfg);
            g_buzzer_async.playing = false;
            SevenSeg_Clear(); // Clear display on exit
            break;
        }
        if(g_game.game_over) break;

        if(HAL_GetTick() > g_game.player.boost_end)
            g_game.player.speed_boost = 0;
        int move_speed = g_game.player.base_speed + g_game.player.speed_boost;

        if (!g_game.game_win && !g_game.game_over) {
            float nx = g_game.player.world_x;
            float ny = g_game.player.world_y;
            float mag = (input.magnitude >0.1f) ? input.magnitude : 0;
            float move = move_speed * mag;

            if(input.direction == N)      ny -= move;
            else if(input.direction == S)  ny += move;
            else if(input.direction == E)  nx += move;
            else if(input.direction == W)  nx -= move;
            else if(input.direction == NE) { nx += move*0.7f; ny -= move*0.7f; }
            else if(input.direction == NW) { nx -= move*0.7f; ny -= move*0.7f; }
            else if(input.direction == SE) { nx += move*0.7f; ny += move*0.7f; }
            else if(input.direction == SW) { nx -= move*0.7f; ny += move*0.7f; }

            if (!isWall(nx, ny) && !isWall(nx+PLAYER_SIZE, ny) && !isWall(nx, ny+PLAYER_SIZE) && !isWall(nx+PLAYER_SIZE, ny+PLAYER_SIZE))
            {
                g_game.player.world_x = nx;
                g_game.player.world_y = ny;
                g_game.hit_obstacle = 0;
                CheckItem();
                CheckSpeedItem();
                CheckFullViewItem();
                CheckTimeFreezeItem(); 
                CheckDoorSwitch();     
            }

            if (isObstacle(g_game.player.world_x, g_game.player.world_y)
                || isObstacle(g_game.player.world_x+PLAYER_SIZE, g_game.player.world_y+PLAYER_SIZE))
            {
                if(!g_game.hit_obstacle) ResetPlayerToStart();
            }

            if(CheckPlayerHitMoveObst() && !g_game.hit_obstacle)
            {
                ResetPlayerToStart();
            }

            int pgx, pgy;
            WorldToMap(g_game.player.world_x, g_game.player.world_y, &pgx, &pgy);
           if (pgx >= egx && pgy >= egy)
            {
                g_game.game_win = true;
                g_game.game_time = (HAL_GetTick() - g_game.start_time)/1000;
                g_game.score += WIN_BASE_SCORE - g_game.game_time * TIME_SCORE_DOWN + g_game.lives * LIFE_SCORE_ADD;
                if(g_game.score < 0) g_game.score = 0;
                
                buzzer_note(&buzzer_cfg, NOTE_G5, 100); HAL_Delay(100);
                buzzer_note(&buzzer_cfg, NOTE_C6, 100); HAL_Delay(100);
                buzzer_note(&buzzer_cfg, NOTE_E6, 100); HAL_Delay(100);
                buzzer_note(&buzzer_cfg, NOTE_G6, 100); HAL_Delay(100);
                buzzer_note(&buzzer_cfg, NOTE_C7, 100); 
            }
        }

        g_game.cam.off_x = (int)g_game.player.world_x - SCREEN_CENTER_X;
        g_game.cam.off_y = (int)g_game.player.world_y - SCREEN_CENTER_Y;

        LCD_Fill_Buffer(UI_BG);
        char buf[40];
        LCD_Draw_Rect(2, 2, 236, 16, UI_TEXT, 0);
        
        if(g_game.is_time_freeze) {
            sprintf(buf,"SCORE:%d  LIVE:%d  FRZ!", (int)g_game.score, g_game.lives);
        } else {
            sprintf(buf,"SCORE:%d  LIVE:%d", (int)g_game.score, g_game.lives);
        }
        LCD_printString(buf, 7,6, UI_TEXT,1);

        int player_wx = (int)g_game.player.world_x;
        int player_wy = (int)g_game.player.world_y;

        // Optimization: Adjust render bounds to reduce invalid rendering area
        int start_x = g_game.cam.off_x / MAZE_BLOCK_SIZE - 1;
        int start_y = g_game.cam.off_y / MAZE_BLOCK_SIZE - 1;
        int end_x = start_x + 17;
        int end_y = start_y + 17;

        if(start_x < 0) start_x = 0;
        if(start_y < 0) start_y = 0;
        if(end_x >= g_game.mazeW) end_x = g_game.mazeW-1;
        if(end_y >= g_game.mazeH) end_y = g_game.mazeH-1;

        for (int y = start_y; y <= end_y; y++) {
            for(int x = start_x; x <= end_x; x++) {
                if(g_game.is_full_view || diff != DIFF_HARD || InFog(player_wx, player_wy, x*MAZE_BLOCK_SIZE, y*MAZE_BLOCK_SIZE, fog_r_sq)) {
                    drawWall(x,y);
                    drawObstacle(x,y);
                    drawItem(x,y);
                    drawSpeedItem(x,y);
                    drawFullViewItem(x,y);
                    drawTimeFreezeItem(x,y); 
                }
            }
        }

        drawSwitchAndDoor();

        for(int i=0; i<g_game.moveObsCnt; i++)
        {
            int mx = g_game.moveObs[i].x;
            int my = g_game.moveObs[i].y;
            if(mx >= start_x && mx <= end_x && my >= start_y && my <= end_y)
            {
                if(g_game.is_full_view || diff != DIFF_HARD || InFog(player_wx, player_wy, mx*MAZE_BLOCK_SIZE, my*MAZE_BLOCK_SIZE, fog_r_sq)) {
                    drawMoveObstacle(mx, my);
                }
            }
        }

        if(g_game.is_full_view || diff != DIFF_HARD || InFog(player_wx, player_wy, egx*MAZE_BLOCK_SIZE, egy*MAZE_BLOCK_SIZE, fog_r_sq))
            drawExit(egx, egy);

        drawPlayerHero(SCREEN_CENTER_X, SCREEN_CENTER_Y, input.direction);

      if (g_game.lives <= 0) {
            // 1. Play failure sound effect
            buzzer_fail_sequence();
            
            // 2. UI Rendering (Enhanced)
            LCD_Fill_Buffer(COLOUR_BLACK);
            
            // Double red border
            LCD_Draw_Rect(10, 10, 220, 220, UI_HAZARD, 0);
            LCD_Draw_Rect(15, 15, 210, 210, UI_HAZARD, 0);
            
            // Title: Centered large text
            LCD_printString("GAME OVER", 55, 60, UI_HAZARD, 2);
            
            // Decorative line
            LCD_Draw_Line(40, 90, 200, 90, UI_WALL_EDGE);
            
            // Hint message
            LCD_printString("Try Again Hero!", 65, 115, UI_TEXT, 1);
            
            sprintf(buf, "FINAL SCORE:%d", (int)g_game.score);
            LCD_printString(buf, 60, 150, UI_PLAYER_ACCENT, 1);
            
            LCD_Refresh(&cfg0);
            
            // 3. Cleanup
            g_buzzer_async.playing = false;
            buzzer_off(&buzzer_cfg);
            SevenSeg_Clear();
            
            HAL_Delay(3000); 
            break;
        }

   if (g_game.game_win) {
            buzzer_note(&buzzer_cfg, NOTE_G5, 100); HAL_Delay(80);
            buzzer_note(&buzzer_cfg, NOTE_C6, 100); HAL_Delay(80);
            buzzer_note(&buzzer_cfg, NOTE_E6, 100); HAL_Delay(80);
            buzzer_note(&buzzer_cfg, NOTE_G6, 100); HAL_Delay(80);
            buzzer_note(&buzzer_cfg, NOTE_C7, 100); HAL_Delay(200); 
            buzzer_off(&buzzer_cfg); 
            
            LCD_Fill_Buffer(COLOUR_BLACK);
            
            LCD_Draw_Rect(10, 10, 220, 220, UI_REWARD, 0);
            LCD_Draw_Rect(12, 12, 216, 216, UI_REWARD, 0);
            
            // Title
            LCD_printString("VICTORY!", 65, 50, UI_REWARD, 2);
            LCD_Draw_Line(50, 80, 190, 80, UI_REWARD);
            
            // Statistics area
            LCD_printString("MISSION REPORT", 75, 100, UI_PLAYER_ACCENT, 1);
            
            // Time display
            sprintf(buf, "Time:  %02ds", g_game.game_time);
            LCD_printString(buf, 60, 130, UI_TEXT, 1);
            
            // Score display
            sprintf(buf, "Score: %d", (int)g_game.score);
            LCD_printString(buf, 60, 155, UI_TEXT, 1);
            
            // Bottom decoration
            LCD_printString("Excellent Work!", 65, 190, UI_REWARD, 1);
            
            LCD_Refresh(&cfg0);
            
            // 3. Cleanup
            g_buzzer_async.playing = false;
            SevenSeg_Clear();
            
            HAL_Delay(3000); 
            break;
        }

        LCD_Refresh(&cfg0);
        uint32_t t = HAL_GetTick() - s;
        if (t < GAME_FRAME_TIME_MS) HAL_Delay(GAME_FRAME_TIME_MS - t);
    }
}

// ===================== Difficulty Selection (with 7-seg display + Item Help Menu) =====================
static Difficulty Game1_SelectDifficulty(void)
{
    SevenSeg_Init(); // Initialize 7-segment display
    int sel = 0;
    Direction last_dir = CENTRE;
    Direction last_h_dir = CENTRE;  // Horizontal direction anti-shake
    bool show_help = false;        // Show item help menu flag
    
    while (1) 
    {
        Input_Read();
        Joystick_Read(&joystick_cfg, &joystick_data);
        Direction dir = joystick_data.direction;

        // Joystick up/down to switch difficulty
        if (dir == N && last_dir != N) 
        {
            sel--;
            if(sel < 0) sel = 2;
        }
        if (dir == S && last_dir != S) 
        {
            sel++;
            if(sel > 2) sel = 0;
        }
        last_dir = dir;

        // Joystick left/right to switch between difficulty/help menu
        if (dir == E && last_h_dir != E) {
            show_help = true;
        }
        if (dir == W && last_h_dir != W) {
            show_help = false;
        }
        last_h_dir = dir;

        // Real-time 7-seg display: 1=Easy  2=Medium  3=Hard
        if(sel == 0)      SevenSeg_DisplayNum(1);
        else if(sel == 1) SevenSeg_DisplayNum(2);
        else              SevenSeg_DisplayNum(3);

        if(!show_help)
        {
            // Difficulty Selection Menu
            LCD_Fill_Buffer(UI_BG);

            // Double border like maze wall
            LCD_Draw_Rect(15, 10, 210, 180, UI_WALL_BODY, 1);
            LCD_Draw_Rect(18, 13, 204, 174, UI_WALL_EDGE, 0);

            // Game title
            LCD_printString("MAZE RUN", 55, 26, UI_TEXT, 2);
            LCD_printString("DIFFICULTY", 62, 55, UI_PLAYER_ACCENT, 1);

            // Three difficulty options
            int item_y[] = {78, 118, 158};
            const char *diff_name[] = {"EASY MODE", "MEDIUM MODE", "HARD MODE"};

            for(int i = 0; i < 3; i++)
            {
                // Highlight selected item
                if(i == sel)
                {
                    LCD_Draw_Rect(35, item_y[i], 160, 28, UI_PORTAL, 1);
                    LCD_Draw_Rect(33, item_y[i]-2, 164, 32, UI_WALL_EDGE, 0);
                    LCD_printString(diff_name[i], 58, item_y[i]+6, UI_BG, 2);
                }
                else
                {
                    // Normal text for unselected items
                    LCD_printString(diff_name[i], 58, item_y[i]+6, UI_TEXT, 1);
                }
            }

            // Bottom control hints
            LCD_printString("R:HELP | UP/DOWN:SEL | BTN3:OK", 10, 200, UI_FLOOR_DOT, 1);
            
            // Draw player preview at bottom-right corner
            drawPlayerHero(190, 165, CENTRE); 
        }
        else
        {
            // Item & Obstacle Guide Menu
            LCD_Fill_Buffer(UI_BG);
            LCD_printString("ITEM & OBSTACLE GUIDE", 25, 15, UI_PLAYER_ACCENT, 1);
            LCD_Draw_Line(20, 35, 220, 35, UI_WALL_EDGE);

            // Row 1: Wall/Door | Static Obstacle
            int tx = 30, ty = 50;
            LCD_Draw_Rect(tx + 1, ty + 1, MAZE_BLOCK_SIZE - 2, MAZE_BLOCK_SIZE - 2, UI_WALL_BODY, 1);
            LCD_Draw_Rect(tx + 1, ty + 1, MAZE_BLOCK_SIZE - 2, MAZE_BLOCK_SIZE - 2, UI_WALL_EDGE, 0);
            LCD_Draw_Line(tx + 3, ty + 5, tx + 12, ty + 5, UI_WALL_EDGE);
            LCD_Draw_Line(tx + 4, ty + 10, tx + 13, ty + 10, UI_WALL_EDGE);
            LCD_printString("Wall/Door", 50, 52, UI_TEXT, 1);

            tx = 150; ty = 50;
            LCD_Draw_Rect(tx + 3, ty + 5, 10, 8, UI_HAZARD, 1);
            LCD_Draw_Rect(tx + 3, ty + 5, 10, 8, UI_TEXT, 0);
            LCD_Draw_Line(tx + 4, ty + 5, tx + 8, ty + 1, UI_TEXT);
            LCD_Draw_Line(tx + 12, ty + 5, tx + 8, ty + 1, UI_TEXT);
            LCD_printString("Hit Penalty", 170, 52, UI_TEXT, 1);

            // Row 2: Moving Obstacle | Score Item
            tx = 30; ty = 75;
            LCD_Draw_Rect(tx + 3, ty + 3, 10, 10, UI_HAZARD, 1);
            LCD_Draw_Rect(tx + 3, ty + 3, 10, 10, UI_TEXT, 0);
            LCD_Set_Pixel(tx + 6, ty + 7, UI_TEXT);
            LCD_Set_Pixel(tx + 10, ty + 7, UI_TEXT);
            LCD_printString("Move Obst.", 50, 77, UI_TEXT, 1);

            tx = 150; ty = 75;
            LCD_Draw_Rect(tx + 5, ty + 5, 6, 6, UI_REWARD, 1);
            LCD_Draw_Rect(tx + 5, ty + 5, 6, 6, UI_TEXT, 0);
            drawTinySpark(tx + 8, ty + 8, UI_TEXT);
            LCD_printString("Add Score", 170, 77, UI_TEXT, 1);

            // Row 3: Speed Boost | Full View
            tx = 30; ty = 100;
            LCD_Draw_Rect(tx + 3, ty + 3, 10, 10, UI_PLAYER_ACCENT, 1);
            LCD_Draw_Rect(tx + 3, ty + 3, 10, 10, UI_TEXT, 0);
            LCD_Draw_Line(tx + 10, ty + 4, tx + 6, ty + 8, UI_TEXT);
            LCD_Draw_Line(tx + 6, ty + 8, tx + 10, ty + 8, UI_TEXT);
            LCD_Draw_Line(tx + 10, ty + 8, tx + 6, ty + 13, UI_TEXT);
            LCD_printString("Speed Boost", 50, 102, UI_TEXT, 1);

            tx = 150; ty = 100;
            LCD_Draw_Rect(tx + 2, ty + 5, 12, 6, COLOUR_FULLVIEW, 1);
            LCD_Draw_Rect(tx + 2, ty + 5, 12, 6, UI_TEXT, 0);
            LCD_Draw_Rect(tx + 6, ty + 6, 4, 4, UI_TEXT, 1);
            LCD_printString("Full View", 170, 102, UI_TEXT, 1);

            // Row 4: Time Freeze | Door Switch
            tx = 30; ty = 125;
            LCD_Draw_Rect(tx + 3, ty + 3, 10, 10, UI_PLAYER_MAGIC, 1);
            LCD_Draw_Rect(tx + 3, ty + 3, 10, 10, UI_TEXT, 0);
            LCD_Draw_Line(tx + 8, ty + 4, tx + 8, ty + 12, UI_TEXT);
            LCD_Draw_Line(tx + 4, ty + 8, tx + 12, ty + 8, UI_TEXT);
            LCD_printString("Time Freeze", 50, 127, UI_TEXT, 1);

            tx = 150; ty = 125;
            LCD_Draw_Rect(tx + 4, ty + 5, 8, 7, COLOUR_SWITCH, 1);
            LCD_Draw_Rect(tx + 4, ty + 5, 8, 7, UI_TEXT, 0);
            LCD_Draw_Line(tx + 7, ty + 5, tx + 10, ty + 2, UI_TEXT);
            LCD_printString("Open Door", 170, 127, UI_TEXT, 1);

            // Row 5: Exit | Player
            tx = 30; ty = 150;
            LCD_Draw_Rect(tx + 2, ty + 2, MAZE_BLOCK_SIZE - 4, MAZE_BLOCK_SIZE - 4, UI_PORTAL, 1);
            LCD_Draw_Rect(tx + 2, ty + 2, MAZE_BLOCK_SIZE - 4, MAZE_BLOCK_SIZE - 4, UI_TEXT, 0);
            LCD_Draw_Rect(tx + 6, ty + 6, 4, 4, UI_TEXT, 1);
            LCD_printString("Exit(Win)", 50, 152, UI_TEXT, 1);

            tx = 155; ty = 160;
            LCD_Draw_Rect(tx - 4, ty - 10, 8, 6, UI_TEXT, 1);       
            LCD_Draw_Rect(tx - 5, ty - 12, 10, 3, UI_REWARD, 1);        
            LCD_Draw_Rect(tx - 5, ty - 4, 10, 9, UI_PLAYER_BODY, 1);           
            LCD_Draw_Rect(tx - 5, ty - 4, 10, 9, UI_TEXT, 0);
            LCD_printString("Hero", 170, 152, UI_TEXT, 1);

            // Bottom control hints
            LCD_printString("L:BACK | BTN3:START", 20, 200, UI_FLOOR_DOT, 1);
        }

        LCD_Refresh(&cfg0);

        if (current_input.btn3_pressed) {
            buzzer_off(&buzzer_cfg);
            break;
        }
        HAL_Delay(80);
    }
    return (Difficulty)sel;
}

// Game 1 Main Entry
MenuState Game1_Run(void)
{
    memset(&g_game, 0, sizeof(GameState));
    memset(&g_buzzer_async, 0, sizeof(BuzzerAsync));
    buzzer_off(&buzzer_cfg);

    Difficulty diff = Game1_SelectDifficulty();
    RunGameLogic(diff);
    return MENU_STATE_HOME;
}
