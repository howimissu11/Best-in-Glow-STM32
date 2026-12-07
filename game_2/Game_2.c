#include "Game_2.h"
#include "InputHandler.h"
#include "Menu.h"
#include "LCD.h"
#include "PWM.h"
#include "Buzzer.h"
#include "Joystick.h"
#include "main.h"
#include "stm32l4xx_hal.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * ============================================================================
 * External hardware objects created in main.c
 * ============================================================================
 */
extern ST7789V2_cfg_t cfg0;
extern Buzzer_cfg_t buzzer_cfg;
extern PWM_cfg_t pwm_cfg;
extern Joystick_cfg_t joystick_cfg;
extern Joystick_t joystick_data;

/*
 * ============================================================================
 * Public cross-level reward state
 * ============================================================================
 */
uint8_t g_game2_enhanced_weapon_unlocked = 0;

uint8_t Game2_IsEnhancedWeaponUnlocked(void)
{
    return g_game2_enhanced_weapon_unlocked;
}

uint8_t Game2_GetBossDamageMultiplier(void)
{
    return g_game2_enhanced_weapon_unlocked ? 2U : 1U;
}

uint8_t Game2_GetEnhancedAttackRangeBonus(void)
{
    return g_game2_enhanced_weapon_unlocked ? 1U : 0U;
}

uint8_t Game2_GetEnhancedAttackFrequencyBonus(void)
{
    return g_game2_enhanced_weapon_unlocked ? 1U : 0U;
}

/*
 * ============================================================================
 * LCD palette index definitions
 * The LCD library uses palette indexes 0..15, not RGB565 values.
 * ============================================================================
 */
#define C_BLACK       0U
#define C_WHITE       1U
#define C_RED         2U
#define C_GREEN       3U
#define C_BLUE        4U
#define C_ORANGE      5U
#define C_YELLOW      6U
#define C_PINK        7U
#define C_PURPLE      8U
#define C_NAVY        9U
#define C_GOLD        10U
#define C_VIOLET      11U
#define C_BROWN       12U
#define C_GREY        13U
#define C_CYAN        14U
#define C_MAGENTA     15U


/*
 * ============================================================================
 * Unified pixel/MOBA style aliases
 * Matches the visual language used by Game 1 and Game 3 while keeping the
 * original Game 2 mechanics untouched.
 * ============================================================================
 */
#define UI_BG               C_BLACK
#define UI_PANEL            C_NAVY
#define UI_PANEL_EDGE       C_GOLD
#define UI_PANEL_SHADOW     C_PURPLE
#define UI_TEXT             C_WHITE
#define UI_MUTED            C_GREY
#define UI_PLAYER_BODY      C_BLUE
#define UI_PLAYER_ACCENT    C_YELLOW
#define UI_PLAYER_MAGIC     C_CYAN
#define UI_WALL_BODY        C_BROWN
#define UI_WALL_EDGE        C_GREY
#define UI_FLOOR_DOT        C_NAVY
#define UI_HAZARD           C_RED
#define UI_REWARD           C_ORANGE
#define UI_ATTACK           C_GOLD
#define UI_PORTAL           C_GREEN

/*
 * ============================================================================
 * GPIO RGB LED mapping
 * PC6/PC8/PC9 drive the R/G/B legs of one 5mm four-pin RGB LED.
 * PC7 is reserved by Game 3's seven-segment display.
 * Default wiring is common-cathode: GPIO_PIN_SET turns the colour on.
 * If you use a common-anode RGB LED, change GAME2_RGB_COMMON_ANODE to 1U.
 * ============================================================================
 */
#define GAME2_RGB_R_PORT        GPIOC
#define GAME2_RGB_R_PIN         GPIO_PIN_6
#define GAME2_RGB_G_PORT        GPIOC
#define GAME2_RGB_G_PIN         GPIO_PIN_8
#define GAME2_RGB_B_PORT        GPIOC
#define GAME2_RGB_B_PIN         GPIO_PIN_9
#define GAME2_RGB_COMMON_ANODE  0U

/*
 * ============================================================================
 * BT4 mapping for the gem encyclopedia button.
 * Game 3 also uses PC4 as the recall button, so Game 2 reads the same
 * physical button directly instead of relying on project-wide BTN4 macros
 * that may point to another CubeMX pin name. Wiring: PC4 to GND, GPIO input
 * with pull-up, pressed = GPIO_PIN_RESET.
 * ============================================================================
 */
#define GAME2_BT4_PORT          GPIOC
#define GAME2_BT4_PIN           GPIO_PIN_4
#define GAME2_BT4_ACTIVE_STATE  GPIO_PIN_RESET
#define GAME2_BT4_DEBOUNCE_MS   30U

/*
 * ============================================================================
 * Game constants
 * ============================================================================
 */
#define GAME2_FRAME_TIME_MS        30U
#define GAME2_SCREEN_W             240
#define GAME2_SCREEN_H             280

#define GAME2_TOP_BAR_H            22
#define GAME2_BOTTOM_BAR_1_Y       234
#define GAME2_BOTTOM_BAR_2_Y       256

#define GAME2_TILE_SIZE            16
#define GAME2_MAP_W                33
#define GAME2_MAP_H                33
#define GAME2_MAP_AREA             (GAME2_MAP_W * GAME2_MAP_H)

#define GAME2_PLAYER_SIZE          8
#define GAME2_PLAYER_MAX_HP        5
#define GAME2_PLAYER_START_GX      2
#define GAME2_PLAYER_START_GY      2
#define GAME2_PLAYER_BASE_SPEED    2.6f

#define GAME2_GEM_TOTAL            8
#define GAME2_MONSTER_MAX          18
#define GAME2_BULLET_MAX           32

#define GAME2_PLANT_COUNT          3
#define GAME2_SKELETON_COUNT       2
#define GAME2_HOUND_COUNT          2

#define GAME2_PLANT_HP             3
#define GAME2_SKELETON_HP          1
#define GAME2_HOUND_HP             2
#define GAME2_HOUND_FRAGMENT_HP    1

#define GAME2_PLANT_FIRE_MS        1200U
#define GAME2_SKELETON_MOVE_MS     360U
#define GAME2_HOUND_MOVE_MS        170U
#define GAME2_SKELETON_RESPAWN_MS  10000U

#define GAME2_BULLET_SPEED         3.4f
#define GAME2_PLAYER_BULLET_SPEED  5.2f
#define GAME2_ATTACK_COOLDOWN_MS   280U
#define GAME2_ENH_ATTACK_COOLDOWN_MS 150U
#define GAME2_PLAYER_DAMAGE_COOLDOWN_MS 700U

#define GAME2_SHIELD_LONGPRESS_MS      2000U
#define GAME2_SHIELD_DURATION_MS       3000U
#define GAME2_SHIELD_COOLDOWN_MS       10000U
#define GAME2_PAUSE_SETTLEMENT_HOLD_MS 3000U

#define GAME2_LED_FLASH_MS         480U
#define GAME2_LED_FLASH_PHASE_MS   120U
#define GAME2_INJURY_FLASH_MS      700U
#define GAME2_INJURY_FLASH_PHASE_MS 90U
#define GAME2_LOW_HP_FLASH_PHASE_MS 80U
#define GAME2_ATTACK_FLASH_MS      120U
#define GAME2_STEP_SOUND_MS        260U

/*
 * ============================================================================
 * Data types
 * ============================================================================
 */
typedef enum {
    GAME2_STATE_EXPLORE = 0,
    GAME2_STATE_BATTLE,
    GAME2_STATE_PAUSED,
    GAME2_STATE_COMPLETE,
    GAME2_STATE_ENCYCLOPEDIA,
    GAME2_STATE_SETTLEMENT,
    GAME2_STATE_GAME_OVER
} Game2RunState;

typedef enum {
    MONSTER_PLANT = 0,
    MONSTER_SKELETON,
    MONSTER_HOUND
} Game2MonsterType;

typedef struct {
    int gx;
    int gy;
    Game2GemType type;
    uint8_t collected;
} Game2Gem;

typedef struct {
    float x;
    float y;
    float aim_dx;
    float aim_dy;
    int hp;
    uint32_t last_damage_tick;
    uint32_t last_attack_tick;
    uint32_t attack_flash_until;
    uint32_t last_step_tick;

    uint8_t shield_active;
    uint8_t shield_absorbed_hit;
    uint32_t shield_end_tick;
    uint32_t shield_ready_tick;
} Game2Player;

typedef struct {
    Game2MonsterType type;
    uint8_t active;
    uint8_t alive;
    uint8_t split_done;
    uint8_t is_fragment;
    int hp;
    int max_hp;
    float x;
    float y;
    float spawn_x;
    float spawn_y;
    uint32_t last_action_tick;
    uint32_t respawn_tick;
} Game2Monster;

typedef struct {
    uint8_t active;
    uint8_t from_player;
    float x;
    float y;
    float dx;
    float dy;
    uint8_t damage;
} Game2Bullet;

typedef struct {
    uint32_t end_tick;
    uint32_t freq;
    uint8_t volume;
    uint8_t playing;
} Game2BuzzerAsync;

typedef struct {
    uint8_t active;
    uint8_t step;
    uint32_t next_tick;
} Game2RewardMelody;

typedef struct {
    uint8_t cave[GAME2_MAP_H][GAME2_MAP_W];
    Game2Gem gems[GAME2_GEM_TOTAL];
    Game2Monster monsters[GAME2_MONSTER_MAX];
    Game2Bullet bullets[GAME2_BULLET_MAX];
    uint8_t gem_count[GAME2_GEM_TYPE_COUNT];

    Game2Player player;
    Game2RunState state;
    Game2RunState previous_state;
    MenuState exit_state;

    uint8_t all_gem_types_collected;
    uint8_t total_gems_collected;
    uint8_t last_nearest_monster;
    uint8_t has_nearest_monster;

    int camera_x;
    int camera_y;

    uint32_t state_start_tick;
    uint32_t gem_led_start_tick;
    uint32_t gem_led_until;
    Game2GemType gem_led_type;
    uint32_t injury_led_start_tick;
    uint32_t injury_led_until;

    uint8_t bt3_holding;
    uint8_t bt3_shield_done;
    uint32_t bt3_hold_tick;

    uint8_t pause_ignore_bt2_until_released;
    uint8_t pause_bt2_holding;
    uint8_t pause_bt2_long_done;
    uint32_t pause_bt2_hold_tick;

    uint8_t bt4_last_held;
    uint8_t bt4_raw_last_held;
    uint8_t bt4_stable_held;
    uint8_t bt4_pressed;
    uint32_t bt4_last_change_tick;

    uint32_t score;
    uint8_t score_gem_types;
    uint8_t score_collection_percent;

    Game2BuzzerAsync buzzer;
    Game2RewardMelody reward_melody;
} Game2Context;

static Game2Context g2;

/*
 * ============================================================================
 * Forward declarations
 * ============================================================================
 */
static void Game2_ResetContext(void);
static void Game2_GenerateCave(void);
static void Game2_ClearStartArea(void);
static int Game2_IsWallCell(int gx, int gy);
static int Game2_IsWallWorld(float x, float y);
static int Game2_CanOccupyWorld(float x, float y);
static void Game2_WorldToCell(float x, float y, int *gx, int *gy);
static void Game2_CellToWorld(int gx, int gy, float *x, float *y);
static int Game2_FindFreeCell(int *gx, int *gy, int away_from_start);
static int Game2_CellUsedByGem(int gx, int gy, int count);
static int Game2_CellUsedByMonster(int gx, int gy, int count);

static void Game2_SpawnGems(void);
static void Game2_SpawnAllMonsters(void);
static void Game2_SpawnMonster(Game2MonsterType type, int gx, int gy, int hp, uint8_t fragment);
static int Game2_FindInactiveMonsterSlot(void);
static void Game2_SplitHound(int index);

static void Game2_UpdateRunning(UserInput joy_input);
static void Game2_UpdateExploreOrBattleState(void);
static void Game2_UpdatePlayer(UserInput joy_input);
static void Game2_TryMovePlayer(float dx, float dy);
static void Game2_PlayerAttack(void);
static void Game2_ApplyDamageToMonster(int index, uint8_t amount);
static void Game2_UpdateBt3HoldLogic(void);
static void Game2_UpdateShieldTimer(void);
static uint32_t Game2_GetAttackCooldown(void);

static void Game2_UpdateMonsters(void);
static void Game2_UpdatePlantMonster(int index);
static void Game2_UpdateSkeletonMonster(int index);
static void Game2_UpdateHoundMonster(int index);
static void Game2_TryMoveMonster(int index, float dx, float dy);
static void Game2_CheckMonsterTouchPlayer(int index);
static void Game2_KillMonster(int index);
static void Game2_RespawnSkeleton(int index);

static void Game2_SpawnPlantRadialBullets(Game2Monster *m);
static int Game2_FindInactiveBulletSlot(void);
static void Game2_UpdateBullets(void);

static void Game2_CheckGemCollection(void);
static void Game2_CheckCompletion(void);
static void Game2_EnterCompleteState(void);
static void Game2_EnterPausedState(Game2RunState return_state);
static uint8_t Game2_UpdatePauseHoldLogic(void);
static void Game2_UpdateSettlementScore(void);
static void Game2_ForceSettlement(void);
static uint8_t Game2_CountGemTypesCollected(void);
static void Game2_EnterGameOverState(void);

static void Game2_DamagePlayer(uint8_t amount);
static int Game2_DistanceSq(float ax, float ay, float bx, float by);
static int Game2_RectDistanceSq(float ax, float ay, float bx, float by);

static void Game2_BuzzerStart(uint32_t freq, uint8_t volume, uint16_t duration_ms);
static void Game2_BuzzerUpdate(void);
static void Game2_BuzzerStop(void);
static void Game2_SoundStep(void);
static void Game2_SoundAttack(void);
static void Game2_SoundHit(void);
static void Game2_SoundKill(void);
static void Game2_SoundGem(Game2GemType type);
static void Game2_StartRewardMelody(void);
static void Game2_UpdateRewardMelody(void);

static uint8_t Game2_IsButton2Held(void);
static uint8_t Game2_IsButton3Held(void);
static uint8_t Game2_IsButton4Held(void);
static void Game2_UpdateBt4Edge(void);

static void Game2_EnableGpioClock(GPIO_TypeDef *port);
static void Game2_InitBt4(void);
static void Game2_RGB_Init(void);
static void Game2_RGB_Set(uint8_t r, uint8_t g, uint8_t b);
static void Game2_LedAllOff(void);
static void Game2_LedSetNormal(void);
static void Game2_LedSetMidHp(void);
static void Game2_LedSetCriticalHp(uint32_t now);
static void Game2_LedSetInjury(uint32_t now);
static void Game2_LedSetGemColour(Game2GemType type);
static void Game2_LedSetGemFlash(uint32_t now);
static void Game2_LedUpdate(void);
static void Game2_LedStartGemFlash(Game2GemType type);

static void Game2_Render(void);
static void Game2_RenderMap(void);
static void Game2_RenderGems(void);
static void Game2_RenderMonsters(void);
static void Game2_RenderBullets(void);
static void Game2_RenderPlayer(void);
static void Game2_RenderHud(void);
static void Game2_RenderPauseOverlay(void);
static void Game2_RenderCompleteScreen(void);
static void Game2_RenderEncyclopediaScreen(void);
static void Game2_RenderSettlementScreen(void);
static void Game2_RenderGameOverScreen(void);
static void Game2_DrawSmallSword(int x, int y);
static void Game2_DrawPanel(int x, int y, int w, int h, uint8_t fill, uint8_t border);
static void Game2_DrawHeartIcon(int x, int y, uint8_t filled);
static void Game2_DrawTinySword(int x, int y, uint8_t colour, uint8_t facing_right);
static void Game2_DrawSparkle(int x, int y, uint8_t colour);
static void Game2_DrawShieldIcon(int x, int y, uint8_t active, uint8_t ready);

static void Game2_DrawMonsterHealthBar(int sx, int sy, int hp, int max_hp);
static void Game2_DrawGemIcon(int x, int y, Game2GemType type, uint8_t collected);
static void Game2_DrawRectSafe(int x, int y, int w, int h, uint8_t colour, uint8_t fill);
static void Game2_DrawPixelSafe(int x, int y, uint8_t colour);
static int Game2_IsOnScreenRect(int x, int y, int w, int h);

/*
 * ============================================================================
 * Public entry point used by main.c
 * ============================================================================
 */
MenuState Game2_Run(void)
{
    Game2_ResetContext();

    while (1) {
        uint32_t frame_start = HAL_GetTick();

        Input_Read();
        Joystick_Read(&joystick_cfg, &joystick_data);
        UserInput joy_input = Joystick_GetInput(&joystick_data);
        Game2_UpdateBt4Edge();

        Game2_BuzzerUpdate();
        Game2_LedUpdate();

        if (g2.state == GAME2_STATE_EXPLORE || g2.state == GAME2_STATE_BATTLE) {
            if (current_input.btn2_pressed) {
                Game2_EnterPausedState(g2.state);
            } else if (g2.bt4_pressed) {
                g2.previous_state = g2.state;
                g2.state = GAME2_STATE_ENCYCLOPEDIA;
                g2.state_start_tick = HAL_GetTick();
                Game2_BuzzerStart(1250U, 55U, 80U);
            } else {
                Game2_UpdateRunning(joy_input);
            }
        } else if (g2.state == GAME2_STATE_PAUSED) {
            if (Game2_UpdatePauseHoldLogic()) {
                break;
            }
            if (g2.state == GAME2_STATE_PAUSED && current_input.btn3_pressed) {
                g2.state = g2.previous_state;
                g2.state_start_tick = HAL_GetTick();
                g2.pause_bt2_holding = 0U;
                g2.pause_bt2_long_done = 0U;
            }
        } else if (g2.state == GAME2_STATE_COMPLETE) {
            Game2_UpdateRewardMelody();
            if (current_input.btn2_pressed) {
                Game2_EnterPausedState(GAME2_STATE_COMPLETE);
            } else if (current_input.btn3_pressed) {
                g2.exit_state = MENU_STATE_GAME_3;
                break;
            }
        } else if (g2.state == GAME2_STATE_ENCYCLOPEDIA) {
            if (current_input.btn2_pressed) {
                Game2_EnterPausedState(GAME2_STATE_ENCYCLOPEDIA);
            } else if (g2.bt4_pressed) {
                g2.state = g2.previous_state;
                g2.state_start_tick = HAL_GetTick();
            }
        } else if (g2.state == GAME2_STATE_SETTLEMENT) {
            if (current_input.btn2_pressed || current_input.btn3_pressed || g2.bt4_pressed) {
                g2.exit_state = MENU_STATE_HOME;
                break;
            }
        } else if (g2.state == GAME2_STATE_GAME_OVER) {
            uint32_t gameover_elapsed = HAL_GetTick() - g2.state_start_tick;
            if (gameover_elapsed >= 1200U &&
                (current_input.btn2_pressed || current_input.btn3_pressed || g2.bt4_pressed)) {
                g2.exit_state = MENU_STATE_HOME;
                break;
            }
        }

        Game2_Render();

        uint32_t frame_time = HAL_GetTick() - frame_start;
        if (frame_time < GAME2_FRAME_TIME_MS) {
            HAL_Delay(GAME2_FRAME_TIME_MS - frame_time);
        }
    }

    Game2_BuzzerStop();
    Game2_LedAllOff();
    PWM_SetDuty(&pwm_cfg, 50);
    return g2.exit_state;
}

/*
 * ============================================================================
 * Initialisation
 * ============================================================================
 */
static void Game2_ResetContext(void)
{
    memset(&g2, 0, sizeof(g2));

    g2.player.hp = GAME2_PLAYER_MAX_HP;
    g2.player.aim_dx = 0.0f;
    g2.player.aim_dy = -1.0f;
    g2.player.shield_active = 0U;
    g2.player.shield_absorbed_hit = 0U;
    g2.player.shield_end_tick = 0U;
    g2.player.shield_ready_tick = 0U;
    g2.player.attack_flash_until = 0;
    g2.player.last_attack_tick = 0;
    g2.player.last_damage_tick = 0;
    g2.player.last_step_tick = 0;

    g2.state = GAME2_STATE_EXPLORE;
    g2.previous_state = GAME2_STATE_EXPLORE;
    g2.exit_state = MENU_STATE_HOME;
    g2.state_start_tick = HAL_GetTick();
    g2.gem_led_start_tick = 0U;
    g2.gem_led_until = 0U;
    g2.gem_led_type = GAME2_GEM_RED;
    g2.injury_led_start_tick = 0U;
    g2.injury_led_until = 0U;

    srand(HAL_GetTick());

    Game2_GenerateCave();
    Game2_ClearStartArea();

    Game2_CellToWorld(GAME2_PLAYER_START_GX, GAME2_PLAYER_START_GY, &g2.player.x, &g2.player.y);
    g2.player.x += 4.0f;
    g2.player.y += 4.0f;

    Game2_SpawnGems();
    Game2_SpawnAllMonsters();

    Game2_BuzzerStop();
    Game2_InitBt4();
    Game2_RGB_Init();
    Game2_LedSetNormal();
    PWM_SetDuty(&pwm_cfg, 50);
}

static void Game2_GenerateCave(void)
{
    for (int y = 0; y < GAME2_MAP_H; y++) {
        for (int x = 0; x < GAME2_MAP_W; x++) {
            if (x == 0 || y == 0 || x == GAME2_MAP_W - 1 || y == GAME2_MAP_H - 1) {
                g2.cave[y][x] = 1U;
            } else {
                g2.cave[y][x] = 0U;
            }
        }
    }

    for (int i = 0; i < 70; i++) {
        int gx = 1 + rand() % (GAME2_MAP_W - 2);
        int gy = 1 + rand() % (GAME2_MAP_H - 2);

        if (gx < 5 && gy < 5) {
            continue;
        }

        g2.cave[gy][gx] = 1U;

        if ((rand() % 100) < 25) {
            int gx2 = gx + ((rand() % 3) - 1);
            int gy2 = gy + ((rand() % 3) - 1);
            if (gx2 > 0 && gx2 < GAME2_MAP_W - 1 && gy2 > 0 && gy2 < GAME2_MAP_H - 1) {
                if (!(gx2 < 5 && gy2 < 5)) {
                    g2.cave[gy2][gx2] = 1U;
                }
            }
        }
    }
}

static void Game2_ClearStartArea(void)
{
    for (int y = 1; y <= 5; y++) {
        for (int x = 1; x <= 5; x++) {
            g2.cave[y][x] = 0U;
        }
    }
}

/*
 * ============================================================================
 * Map and placement helpers
 * ============================================================================
 */
static int Game2_IsWallCell(int gx, int gy)
{
    if (gx < 0 || gx >= GAME2_MAP_W || gy < 0 || gy >= GAME2_MAP_H) {
        return 1;
    }
    return g2.cave[gy][gx] ? 1 : 0;
}

static void Game2_WorldToCell(float x, float y, int *gx, int *gy)
{
    *gx = (int)(x / (float)GAME2_TILE_SIZE);
    *gy = (int)(y / (float)GAME2_TILE_SIZE);
}

static void Game2_CellToWorld(int gx, int gy, float *x, float *y)
{
    *x = (float)(gx * GAME2_TILE_SIZE);
    *y = (float)(gy * GAME2_TILE_SIZE);
}

static int Game2_IsWallWorld(float x, float y)
{
    int gx;
    int gy;
    Game2_WorldToCell(x, y, &gx, &gy);
    return Game2_IsWallCell(gx, gy);
}

static int Game2_CanOccupyWorld(float x, float y)
{
    if (Game2_IsWallWorld(x, y)) return 0;
    if (Game2_IsWallWorld(x + GAME2_PLAYER_SIZE - 1, y)) return 0;
    if (Game2_IsWallWorld(x, y + GAME2_PLAYER_SIZE - 1)) return 0;
    if (Game2_IsWallWorld(x + GAME2_PLAYER_SIZE - 1, y + GAME2_PLAYER_SIZE - 1)) return 0;
    return 1;
}

static int Game2_FindFreeCell(int *gx, int *gy, int away_from_start)
{
    for (int attempt = 0; attempt < 600; attempt++) {
        int x = 1 + rand() % (GAME2_MAP_W - 2);
        int y = 1 + rand() % (GAME2_MAP_H - 2);

        if (Game2_IsWallCell(x, y)) {
            continue;
        }
        if (away_from_start && x < 7 && y < 7) {
            continue;
        }

        *gx = x;
        *gy = y;
        return 1;
    }

    for (int y = 1; y < GAME2_MAP_H - 1; y++) {
        for (int x = 1; x < GAME2_MAP_W - 1; x++) {
            if (!Game2_IsWallCell(x, y)) {
                *gx = x;
                *gy = y;
                return 1;
            }
        }
    }

    *gx = GAME2_PLAYER_START_GX;
    *gy = GAME2_PLAYER_START_GY;
    return 0;
}

static int Game2_CellUsedByGem(int gx, int gy, int count)
{
    for (int i = 0; i < count; i++) {
        if (g2.gems[i].gx == gx && g2.gems[i].gy == gy) {
            return 1;
        }
    }
    return 0;
}

static int Game2_CellUsedByMonster(int gx, int gy, int count)
{
    for (int i = 0; i < count; i++) {
        if (!g2.monsters[i].active) {
            continue;
        }
        int mx;
        int my;
        Game2_WorldToCell(g2.monsters[i].x, g2.monsters[i].y, &mx, &my);
        if (mx == gx && my == gy) {
            return 1;
        }
    }
    return 0;
}

/*
 * ============================================================================
 * Gem system
 * ============================================================================
 */
static void Game2_SpawnGems(void)
{
    for (int i = 0; i < GAME2_GEM_TOTAL; i++) {
        int gx;
        int gy;
        int guard = 0;

        do {
            Game2_FindFreeCell(&gx, &gy, 1);
            guard++;
        } while (Game2_CellUsedByGem(gx, gy, i) && guard < 100);

        g2.gems[i].gx = gx;
        g2.gems[i].gy = gy;
        g2.gems[i].collected = 0U;

        if (i < GAME2_GEM_TYPE_COUNT) {
            g2.gems[i].type = (Game2GemType)i;
        } else {
            g2.gems[i].type = (Game2GemType)(rand() % GAME2_GEM_TYPE_COUNT);
        }
    }
}

static void Game2_CheckGemCollection(void)
{
    int pgx;
    int pgy;
    Game2_WorldToCell(g2.player.x + 4.0f, g2.player.y + 4.0f, &pgx, &pgy);

    for (int i = 0; i < GAME2_GEM_TOTAL; i++) {
        if (g2.gems[i].collected) {
            continue;
        }

        if (g2.gems[i].gx == pgx && g2.gems[i].gy == pgy) {
            Game2GemType type = g2.gems[i].type;
            g2.gems[i].collected = 1U;
            g2.gem_count[type]++;
            g2.total_gems_collected++;

            Game2_SoundGem(type);
            Game2_LedStartGemFlash(type);
            Game2_CheckCompletion();
        }
    }
}

static void Game2_CheckCompletion(void)
{
    for (int i = 0; i < GAME2_GEM_TYPE_COUNT; i++) {
        if (g2.gem_count[i] == 0U) {
            return;
        }
    }

    if (!g2.all_gem_types_collected) {
        g2.all_gem_types_collected = 1U;
        Game2_EnterCompleteState();
    }
}

static void Game2_EnterCompleteState(void)
{
    g_game2_enhanced_weapon_unlocked = 1U;
    g2.state = GAME2_STATE_COMPLETE;
    g2.previous_state = GAME2_STATE_COMPLETE;
    g2.state_start_tick = HAL_GetTick();
    Game2_StartRewardMelody();
}

static void Game2_EnterPausedState(Game2RunState return_state)
{
    g2.previous_state = return_state;
    g2.state = GAME2_STATE_PAUSED;
    g2.state_start_tick = HAL_GetTick();
    g2.pause_ignore_bt2_until_released = Game2_IsButton2Held();
    g2.pause_bt2_holding = 0U;
    g2.pause_bt2_long_done = 0U;
    g2.pause_bt2_hold_tick = 0U;
    Game2_BuzzerStop();
}

static uint8_t Game2_UpdatePauseHoldLogic(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t held = Game2_IsButton2Held();

    if (g2.pause_ignore_bt2_until_released) {
        if (!held) {
            g2.pause_ignore_bt2_until_released = 0U;
        }
        return 0U;
    }

    if (held) {
        if (!g2.pause_bt2_holding) {
            g2.pause_bt2_holding = 1U;
            g2.pause_bt2_long_done = 0U;
            g2.pause_bt2_hold_tick = now;
        } else if (!g2.pause_bt2_long_done &&
                   now - g2.pause_bt2_hold_tick >= GAME2_PAUSE_SETTLEMENT_HOLD_MS) {
            g2.pause_bt2_long_done = 1U;
            Game2_ForceSettlement();
        }
    } else {
        if (g2.pause_bt2_holding) {
            uint8_t was_long = g2.pause_bt2_long_done;
            g2.pause_bt2_holding = 0U;
            g2.pause_bt2_long_done = 0U;
            if (!was_long) {
                g2.exit_state = MENU_STATE_HOME;
                return 1U;
            }
        }
    }

    return 0U;
}

static uint8_t Game2_CountGemTypesCollected(void)
{
    uint8_t count = 0U;
    for (int i = 0; i < GAME2_GEM_TYPE_COUNT; i++) {
        if (g2.gem_count[i] > 0U) {
            count++;
        }
    }
    return count;
}

static void Game2_UpdateSettlementScore(void)
{
    g2.score_gem_types = Game2_CountGemTypesCollected();
    g2.score_collection_percent = (uint8_t)((g2.total_gems_collected * 100U) / GAME2_GEM_TOTAL);
    g2.score = ((uint32_t)g2.total_gems_collected * 100U) +
               ((uint32_t)g2.score_gem_types * 250U) +
               ((uint32_t)g2.player.hp * 50U);
}

static void Game2_ForceSettlement(void)
{
    Game2_UpdateSettlementScore();
    g2.state = GAME2_STATE_SETTLEMENT;
    g2.previous_state = GAME2_STATE_SETTLEMENT;
    g2.state_start_tick = HAL_GetTick();
    Game2_BuzzerStart(950U, 70U, 120U);
}

/*
 * ============================================================================
 * Monster spawning and logic
 * ============================================================================
 */
static void Game2_SpawnAllMonsters(void)
{
    int slot_count = 0;

    for (int i = 0; i < GAME2_PLANT_COUNT; i++) {
        int gx;
        int gy;
        int guard = 0;
        do {
            Game2_FindFreeCell(&gx, &gy, 1);
            guard++;
        } while ((Game2_CellUsedByMonster(gx, gy, slot_count) || Game2_CellUsedByGem(gx, gy, GAME2_GEM_TOTAL)) && guard < 100);
        Game2_SpawnMonster(MONSTER_PLANT, gx, gy, GAME2_PLANT_HP, 0U);
        slot_count++;
    }

    for (int i = 0; i < GAME2_SKELETON_COUNT; i++) {
        int gx;
        int gy;
        int guard = 0;
        do {
            Game2_FindFreeCell(&gx, &gy, 1);
            guard++;
        } while ((Game2_CellUsedByMonster(gx, gy, slot_count) || Game2_CellUsedByGem(gx, gy, GAME2_GEM_TOTAL)) && guard < 100);
        Game2_SpawnMonster(MONSTER_SKELETON, gx, gy, GAME2_SKELETON_HP, 0U);
        slot_count++;
    }

    for (int i = 0; i < GAME2_HOUND_COUNT; i++) {
        int gx;
        int gy;
        int guard = 0;
        do {
            Game2_FindFreeCell(&gx, &gy, 1);
            guard++;
        } while ((Game2_CellUsedByMonster(gx, gy, slot_count) || Game2_CellUsedByGem(gx, gy, GAME2_GEM_TOTAL)) && guard < 100);
        Game2_SpawnMonster(MONSTER_HOUND, gx, gy, GAME2_HOUND_HP, 0U);
        slot_count++;
    }
}

static void Game2_SpawnMonster(Game2MonsterType type, int gx, int gy, int hp, uint8_t fragment)
{
    int slot = Game2_FindInactiveMonsterSlot();
    if (slot < 0) {
        return;
    }

    float wx;
    float wy;
    Game2_CellToWorld(gx, gy, &wx, &wy);
    wx += 4.0f;
    wy += 4.0f;

    g2.monsters[slot].type = type;
    g2.monsters[slot].active = 1U;
    g2.monsters[slot].alive = 1U;
    g2.monsters[slot].split_done = fragment;
    g2.monsters[slot].is_fragment = fragment;
    g2.monsters[slot].hp = hp;
    g2.monsters[slot].max_hp = hp;
    g2.monsters[slot].x = wx;
    g2.monsters[slot].y = wy;
    g2.monsters[slot].spawn_x = wx;
    g2.monsters[slot].spawn_y = wy;
    g2.monsters[slot].last_action_tick = HAL_GetTick() + (uint32_t)(slot * 97U);
    g2.monsters[slot].respawn_tick = 0U;
}

static int Game2_FindInactiveMonsterSlot(void)
{
    for (int i = 0; i < GAME2_MONSTER_MAX; i++) {
        if (!g2.monsters[i].active) {
            return i;
        }
    }
    return -1;
}

static void Game2_UpdateMonsters(void)
{
    g2.has_nearest_monster = 0U;
    int best_dist = 2147483647;

    for (int i = 0; i < GAME2_MONSTER_MAX; i++) {
        if (!g2.monsters[i].active) {
            continue;
        }

        if (!g2.monsters[i].alive) {
            if (g2.monsters[i].type == MONSTER_SKELETON) {
                Game2_RespawnSkeleton(i);
            }
            continue;
        }

        if (g2.monsters[i].type == MONSTER_PLANT) {
            Game2_UpdatePlantMonster(i);
        } else if (g2.monsters[i].type == MONSTER_SKELETON) {
            Game2_UpdateSkeletonMonster(i);
        } else if (g2.monsters[i].type == MONSTER_HOUND) {
            Game2_UpdateHoundMonster(i);
        }

        Game2_CheckMonsterTouchPlayer(i);

        int dist = Game2_RectDistanceSq(g2.player.x, g2.player.y, g2.monsters[i].x, g2.monsters[i].y);
        if (dist < best_dist) {
            best_dist = dist;
            g2.last_nearest_monster = (uint8_t)i;
            g2.has_nearest_monster = 1U;
        }
    }
}

static void Game2_UpdatePlantMonster(int index)
{
    Game2Monster *m = &g2.monsters[index];
    uint32_t now = HAL_GetTick();

    if (now - m->last_action_tick >= GAME2_PLANT_FIRE_MS) {
        m->last_action_tick = now;
        Game2_SpawnPlantRadialBullets(m);
    }
}

static void Game2_UpdateSkeletonMonster(int index)
{
    Game2Monster *m = &g2.monsters[index];
    uint32_t now = HAL_GetTick();

    if (now - m->last_action_tick < GAME2_SKELETON_MOVE_MS) {
        return;
    }
    m->last_action_tick = now;

    float dx = 0.0f;
    float dy = 0.0f;

    if (g2.player.x > m->x + 2.0f) dx = 0.9f;
    else if (g2.player.x < m->x - 2.0f) dx = -0.9f;

    if (g2.player.y > m->y + 2.0f) dy = 0.9f;
    else if (g2.player.y < m->y - 2.0f) dy = -0.9f;

    Game2_TryMoveMonster(index, dx, dy);
}

static void Game2_UpdateHoundMonster(int index)
{
    Game2Monster *m = &g2.monsters[index];
    uint32_t now = HAL_GetTick();

    if (now - m->last_action_tick < GAME2_HOUND_MOVE_MS) {
        return;
    }
    m->last_action_tick = now;

    float speed = m->is_fragment ? 1.2f : 1.6f;
    float dx = 0.0f;
    float dy = 0.0f;

    if (g2.player.x > m->x + 2.0f) dx = speed;
    else if (g2.player.x < m->x - 2.0f) dx = -speed;

    if (g2.player.y > m->y + 2.0f) dy = speed;
    else if (g2.player.y < m->y - 2.0f) dy = -speed;

    Game2_TryMoveMonster(index, dx, dy);
}

static void Game2_TryMoveMonster(int index, float dx, float dy)
{
    Game2Monster *m = &g2.monsters[index];

    if (dx != 0.0f && Game2_CanOccupyWorld(m->x + dx, m->y)) {
        m->x += dx;
    }
    if (dy != 0.0f && Game2_CanOccupyWorld(m->x, m->y + dy)) {
        m->y += dy;
    }
}

static void Game2_CheckMonsterTouchPlayer(int index)
{
    if (Game2_RectDistanceSq(g2.player.x, g2.player.y, g2.monsters[index].x, g2.monsters[index].y) < 96) {
        Game2_DamagePlayer(1U);
    }
}

static void Game2_KillMonster(int index)
{
    Game2Monster *m = &g2.monsters[index];

    if (m->type == MONSTER_SKELETON) {
        m->alive = 0U;
        m->hp = 0;
        m->respawn_tick = HAL_GetTick() + GAME2_SKELETON_RESPAWN_MS;
    } else {
        m->alive = 0U;
        m->active = 0U;
        m->hp = 0;
    }

    Game2_SoundKill();
}

static void Game2_RespawnSkeleton(int index)
{
    Game2Monster *m = &g2.monsters[index];

    if (m->respawn_tick != 0U && HAL_GetTick() >= m->respawn_tick) {
        m->alive = 1U;
        m->hp = GAME2_SKELETON_HP;
        m->x = m->spawn_x;
        m->y = m->spawn_y;
        m->respawn_tick = 0U;
        m->last_action_tick = HAL_GetTick();
        Game2_BuzzerStart(700U, 45U, 80U);
    }
}

static void Game2_SplitHound(int index)
{
    Game2Monster old = g2.monsters[index];

    g2.monsters[index].alive = 0U;
    g2.monsters[index].active = 0U;

    const int offset[3][2] = {
        {0, 0},
        {1, 0},
        {0, 1}
    };

    int base_gx;
    int base_gy;
    Game2_WorldToCell(old.x, old.y, &base_gx, &base_gy);

    for (int n = 0; n < 3; n++) {
        int gx = base_gx + offset[n][0];
        int gy = base_gy + offset[n][1];

        if (Game2_IsWallCell(gx, gy)) {
            gx = base_gx;
            gy = base_gy;
        }
        Game2_SpawnMonster(MONSTER_HOUND, gx, gy, GAME2_HOUND_FRAGMENT_HP, 1U);
    }

    Game2_BuzzerStart(1500U, 75U, 120U);
}

/*
 * ============================================================================
 * Player movement and combat
 * ============================================================================
 */
static void Game2_UpdateRunning(UserInput joy_input)
{
    if (current_input.btn3_pressed) {
        Game2_PlayerAttack();
    }

    Game2_UpdateBt3HoldLogic();
    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    Game2_UpdatePlayer(joy_input);
    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    Game2_UpdateMonsters();
    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    Game2_UpdateBullets();
    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    Game2_UpdateShieldTimer();
    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    Game2_CheckGemCollection();
    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    Game2_UpdateExploreOrBattleState();
}

static void Game2_UpdatePlayer(UserInput joy_input)
{
    float mag = joy_input.magnitude;
    if (mag < 0.12f) {
        return;
    }
    if (mag > 1.0f) {
        mag = 1.0f;
    }

    float speed = GAME2_PLAYER_BASE_SPEED * mag;
    float dx = 0.0f;
    float dy = 0.0f;

    if (joy_input.direction == N) {
        dy = -speed;
    } else if (joy_input.direction == S) {
        dy = speed;
    } else if (joy_input.direction == E) {
        dx = speed;
    } else if (joy_input.direction == W) {
        dx = -speed;
    } else if (joy_input.direction == NE) {
        dx = speed * 0.7f;
        dy = -speed * 0.7f;
    } else if (joy_input.direction == NW) {
        dx = -speed * 0.7f;
        dy = -speed * 0.7f;
    } else if (joy_input.direction == SE) {
        dx = speed * 0.7f;
        dy = speed * 0.7f;
    } else if (joy_input.direction == SW) {
        dx = -speed * 0.7f;
        dy = speed * 0.7f;
    }

    if (dx != 0.0f || dy != 0.0f) {
        g2.player.aim_dx = (dx > 0.05f) ? 1.0f : ((dx < -0.05f) ? -1.0f : 0.0f);
        g2.player.aim_dy = (dy > 0.05f) ? 1.0f : ((dy < -0.05f) ? -1.0f : 0.0f);
        Game2_TryMovePlayer(dx, dy);
        Game2_SoundStep();
    }
}

static void Game2_TryMovePlayer(float dx, float dy)
{
    if (dx != 0.0f && Game2_CanOccupyWorld(g2.player.x + dx, g2.player.y)) {
        g2.player.x += dx;
    }
    if (dy != 0.0f && Game2_CanOccupyWorld(g2.player.x, g2.player.y + dy)) {
        g2.player.y += dy;
    }
}


static uint32_t Game2_GetAttackCooldown(void)
{
    return g_game2_enhanced_weapon_unlocked ? GAME2_ENH_ATTACK_COOLDOWN_MS : GAME2_ATTACK_COOLDOWN_MS;
}

static void Game2_PlayerAttack(void)
{
    uint32_t now = HAL_GetTick();
    if (now - g2.player.last_attack_tick < Game2_GetAttackCooldown()) {
        return;
    }

    int slot = Game2_FindInactiveBulletSlot();
    if (slot < 0) {
        return;
    }

    float dx = g2.player.aim_dx;
    float dy = g2.player.aim_dy;
    if (dx == 0.0f && dy == 0.0f) {
        dy = -1.0f;
    }

    g2.player.last_attack_tick = now;
    g2.player.attack_flash_until = now + GAME2_ATTACK_FLASH_MS;

    g2.bullets[slot].active = 1U;
    g2.bullets[slot].from_player = 1U;
    g2.bullets[slot].x = g2.player.x + 4.0f;
    g2.bullets[slot].y = g2.player.y + 4.0f;
    g2.bullets[slot].dx = dx * GAME2_PLAYER_BULLET_SPEED;
    g2.bullets[slot].dy = dy * GAME2_PLAYER_BULLET_SPEED;
    g2.bullets[slot].damage = g_game2_enhanced_weapon_unlocked ? 2U : 1U;

    Game2_SoundAttack();
}

static void Game2_ApplyDamageToMonster(int index, uint8_t amount)
{
    Game2Monster *m = &g2.monsters[index];

    if (!m->active || !m->alive) {
        return;
    }

    if (m->type == MONSTER_HOUND && !m->split_done && m->hp == GAME2_HOUND_HP) {
        Game2_SplitHound(index);
        return;
    }

    m->hp -= amount;
    if (m->hp <= 0) {
        Game2_KillMonster(index);
    }
}

static void Game2_UpdateBt3HoldLogic(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t held = Game2_IsButton3Held();

    if (held) {
        if (!g2.bt3_holding) {
            g2.bt3_holding = 1U;
            g2.bt3_shield_done = 0U;
            g2.bt3_hold_tick = now;
        }

        uint32_t held_ms = now - g2.bt3_hold_tick;

        if (!g2.bt3_shield_done && held_ms >= GAME2_SHIELD_LONGPRESS_MS) {
            g2.bt3_shield_done = 1U;
            if (!g2.player.shield_active && now >= g2.player.shield_ready_tick) {
                g2.player.shield_active = 1U;
                g2.player.shield_absorbed_hit = 0U;
                g2.player.shield_end_tick = now + GAME2_SHIELD_DURATION_MS;
                g2.player.shield_ready_tick = now + GAME2_SHIELD_COOLDOWN_MS;
                Game2_BuzzerStart(1700U, 65U, 90U);
            }
        }
    } else {
        g2.bt3_holding = 0U;
        g2.bt3_shield_done = 0U;
    }
}

static void Game2_UpdateShieldTimer(void)
{
    uint32_t now = HAL_GetTick();

    if (g2.player.shield_active && now >= g2.player.shield_end_tick) {
        uint8_t should_heal = !g2.player.shield_absorbed_hit;
        g2.player.shield_active = 0U;
        g2.player.shield_absorbed_hit = 0U;

        if (should_heal && g2.player.hp < GAME2_PLAYER_MAX_HP) {
            g2.player.hp++;
            Game2_BuzzerStart(1850U, 65U, 70U);
        }
    }
}

static void Game2_UpdateExploreOrBattleState(void)
{
    uint8_t battle = 0U;

    if (g2.state != GAME2_STATE_EXPLORE && g2.state != GAME2_STATE_BATTLE) {
        return;
    }

    for (int i = 0; i < GAME2_BULLET_MAX; i++) {
        if (g2.bullets[i].active) {
            battle = 1U;
            break;
        }
    }

    if (!battle) {
        for (int i = 0; i < GAME2_MONSTER_MAX; i++) {
            if (!g2.monsters[i].active || !g2.monsters[i].alive) {
                continue;
            }
            if (Game2_RectDistanceSq(g2.player.x, g2.player.y, g2.monsters[i].x, g2.monsters[i].y) < 2304) {
                battle = 1U;
                break;
            }
        }
    }

    g2.state = battle ? GAME2_STATE_BATTLE : GAME2_STATE_EXPLORE;
}

/*
 * ============================================================================
 * Bullet system
 * ============================================================================
 */
static int Game2_FindInactiveBulletSlot(void)
{
    for (int i = 0; i < GAME2_BULLET_MAX; i++) {
        if (!g2.bullets[i].active) {
            return i;
        }
    }
    return -1;
}

static void Game2_SpawnPlantRadialBullets(Game2Monster *m)
{
    const float dirs[8][2] = {
        { 0.0f, -1.0f},
        { 0.7f, -0.7f},
        { 1.0f,  0.0f},
        { 0.7f,  0.7f},
        { 0.0f,  1.0f},
        {-0.7f,  0.7f},
        {-1.0f,  0.0f},
        {-0.7f, -0.7f}
    };

    for (int d = 0; d < 8; d++) {
        int slot = Game2_FindInactiveBulletSlot();
        if (slot < 0) {
            return;
        }

        g2.bullets[slot].active = 1U;
        g2.bullets[slot].from_player = 0U;
        g2.bullets[slot].x = m->x + 4.0f;
        g2.bullets[slot].y = m->y + 4.0f;
        g2.bullets[slot].dx = dirs[d][0] * GAME2_BULLET_SPEED;
        g2.bullets[slot].dy = dirs[d][1] * GAME2_BULLET_SPEED;
        g2.bullets[slot].damage = 1U;
    }

    Game2_BuzzerStart(900U, 35U, 40U);
}

static void Game2_UpdateBullets(void)
{
    for (int i = 0; i < GAME2_BULLET_MAX; i++) {
        Game2Bullet *b = &g2.bullets[i];
        if (!b->active) {
            continue;
        }

        b->x += b->dx;
        b->y += b->dy;

        if (b->x < 0.0f || b->y < 0.0f ||
            b->x > (float)(GAME2_MAP_W * GAME2_TILE_SIZE) ||
            b->y > (float)(GAME2_MAP_H * GAME2_TILE_SIZE)) {
            b->active = 0U;
            continue;
        }

        if (Game2_IsWallWorld(b->x, b->y)) {
            b->active = 0U;
            continue;
        }

        if (b->from_player) {
            for (int m_index = 0; m_index < GAME2_MONSTER_MAX; m_index++) {
                Game2Monster *m = &g2.monsters[m_index];
                if (!m->active || !m->alive) {
                    continue;
                }
                if (Game2_RectDistanceSq(m->x, m->y, b->x, b->y) < 100) {
                    b->active = 0U;
                    Game2_ApplyDamageToMonster(m_index, b->damage);
                    break;
                }
            }
        } else {
            if (Game2_RectDistanceSq(g2.player.x, g2.player.y, b->x, b->y) < 64) {
                b->active = 0U;
                Game2_DamagePlayer(b->damage);
            }
        }
    }
}

/*
 * ============================================================================
 * Player damage and distance helpers
 * ============================================================================
 */
static void Game2_DamagePlayer(uint8_t amount)
{
    uint32_t now = HAL_GetTick();

    if (now - g2.player.last_damage_tick < GAME2_PLAYER_DAMAGE_COOLDOWN_MS) {
        return;
    }

    g2.player.last_damage_tick = now;
    g2.injury_led_start_tick = now;
    g2.injury_led_until = now + GAME2_INJURY_FLASH_MS;

    if (g2.player.shield_active) {
        g2.player.shield_active = 0U;
        g2.player.shield_absorbed_hit = 1U;
        Game2_BuzzerStart(2200U, 70U, 80U);
        return;
    }

    if (g2.player.hp > 0) {
        g2.player.hp -= amount;
        if (g2.player.hp < 0) {
            g2.player.hp = 0;
        }
    }

    Game2_SoundHit();

    if (g2.player.hp <= 0) {
        Game2_EnterGameOverState();
    }
}

static void Game2_EnterGameOverState(void)
{
    g2.player.hp = 0;
    Game2_UpdateSettlementScore();
    g2.state = GAME2_STATE_GAME_OVER;
    g2.previous_state = GAME2_STATE_GAME_OVER;
    g2.state_start_tick = HAL_GetTick();
    Game2_BuzzerStart(180U, 90U, 350U);
}

static int Game2_DistanceSq(float ax, float ay, float bx, float by)
{
    int dx = (int)(ax - bx);
    int dy = (int)(ay - by);
    return dx * dx + dy * dy;
}

static int Game2_RectDistanceSq(float ax, float ay, float bx, float by)
{
    return Game2_DistanceSq(ax + 4.0f, ay + 4.0f, bx + 4.0f, by + 4.0f);
}

/*
 * ============================================================================
 * Sound system
 * ============================================================================
 */
static void Game2_BuzzerStart(uint32_t freq, uint8_t volume, uint16_t duration_ms)
{
    buzzer_tone(&buzzer_cfg, freq, volume);
    g2.buzzer.freq = freq;
    g2.buzzer.volume = volume;
    g2.buzzer.end_tick = HAL_GetTick() + duration_ms;
    g2.buzzer.playing = 1U;
}

static void Game2_BuzzerUpdate(void)
{
    if (g2.buzzer.playing && HAL_GetTick() >= g2.buzzer.end_tick) {
        Game2_BuzzerStop();
    }
}

static void Game2_BuzzerStop(void)
{
    buzzer_off(&buzzer_cfg);
    g2.buzzer.playing = 0U;
}

static void Game2_SoundStep(void)
{
    uint32_t now = HAL_GetTick();
    if (now - g2.player.last_step_tick >= GAME2_STEP_SOUND_MS) {
        g2.player.last_step_tick = now;
        Game2_BuzzerStart(260U, 22U, 24U);
    }
}

static void Game2_SoundAttack(void)
{
    Game2_BuzzerStart(1350U, 55U, 60U);
}

static void Game2_SoundHit(void)
{
    Game2_BuzzerStart(360U, 85U, 130U);
}

static void Game2_SoundKill(void)
{
    Game2_BuzzerStart(1750U, 80U, 90U);
}

static void Game2_SoundGem(Game2GemType type)
{
    if (type == GAME2_GEM_RED) {
        Game2_BuzzerStart(1000U, 70U, 70U);
    } else if (type == GAME2_GEM_BLUE) {
        Game2_BuzzerStart(1200U, 70U, 70U);
    } else if (type == GAME2_GEM_GREEN) {
        Game2_BuzzerStart(1450U, 70U, 80U);
    } else {
        Game2_BuzzerStart(2100U, 85U, 130U);
    }
}

static void Game2_StartRewardMelody(void)
{
    g2.reward_melody.active = 1U;
    g2.reward_melody.step = 0U;
    g2.reward_melody.next_tick = 0U;
}

static void Game2_UpdateRewardMelody(void)
{
    static const uint16_t tones[] = { 1200U, 1500U, 1800U, 2200U, 2600U };
    uint32_t now = HAL_GetTick();

    if (!g2.reward_melody.active) {
        return;
    }
    if (g2.reward_melody.next_tick != 0U && now < g2.reward_melody.next_tick) {
        return;
    }

    if (g2.reward_melody.step >= (uint8_t)(sizeof(tones) / sizeof(tones[0]))) {
        g2.reward_melody.active = 0U;
        return;
    }

    Game2_BuzzerStart(tones[g2.reward_melody.step], 75U, 140U);
    g2.reward_melody.step++;
    g2.reward_melody.next_tick = now + 170U;
}

/*
 * ============================================================================
 * LED feedback
 * ============================================================================
 */
static uint8_t Game2_IsButton2Held(void)
{
    return (HAL_GPIO_ReadPin(BTN2_GPIO_Port, BTN2_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
}

static uint8_t Game2_IsButton3Held(void)
{
    return (HAL_GPIO_ReadPin(BTN3_GPIO_Port, BTN3_Pin) == GPIO_PIN_RESET) ? 1U : 0U;
}

static uint8_t Game2_IsButton4Held(void)
{
    return (HAL_GPIO_ReadPin(GAME2_BT4_PORT, GAME2_BT4_PIN) == GAME2_BT4_ACTIVE_STATE) ? 1U : 0U;
}

static void Game2_UpdateBt4Edge(void)
{
    uint32_t now = HAL_GetTick();
    uint8_t raw_held = Game2_IsButton4Held();

    g2.bt4_pressed = 0U;

    if (raw_held != g2.bt4_raw_last_held) {
        g2.bt4_raw_last_held = raw_held;
        g2.bt4_last_change_tick = now;
    }

    if ((now - g2.bt4_last_change_tick) < GAME2_BT4_DEBOUNCE_MS) {
        return;
    }

    if (raw_held != g2.bt4_stable_held) {
        g2.bt4_stable_held = raw_held;
        if (g2.bt4_stable_held && !g2.bt4_last_held) {
            g2.bt4_pressed = 1U;
        }
        g2.bt4_last_held = g2.bt4_stable_held;
    }
}

static void Game2_RGB_Set(uint8_t r, uint8_t g, uint8_t b)
{
#if GAME2_RGB_COMMON_ANODE
    HAL_GPIO_WritePin(GAME2_RGB_R_PORT, GAME2_RGB_R_PIN, r ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(GAME2_RGB_G_PORT, GAME2_RGB_G_PIN, g ? GPIO_PIN_RESET : GPIO_PIN_SET);
    HAL_GPIO_WritePin(GAME2_RGB_B_PORT, GAME2_RGB_B_PIN, b ? GPIO_PIN_RESET : GPIO_PIN_SET);
#else
    HAL_GPIO_WritePin(GAME2_RGB_R_PORT, GAME2_RGB_R_PIN, r ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAME2_RGB_G_PORT, GAME2_RGB_G_PIN, g ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GAME2_RGB_B_PORT, GAME2_RGB_B_PIN, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
#endif
}

static void Game2_EnableGpioClock(GPIO_TypeDef *port)
{
    if (port == GPIOA) {
        __HAL_RCC_GPIOA_CLK_ENABLE();
    } else if (port == GPIOB) {
        __HAL_RCC_GPIOB_CLK_ENABLE();
    } else if (port == GPIOC) {
        __HAL_RCC_GPIOC_CLK_ENABLE();
    }
#ifdef GPIOD
    else if (port == GPIOD) {
        __HAL_RCC_GPIOD_CLK_ENABLE();
    }
#endif
#ifdef GPIOE
    else if (port == GPIOE) {
        __HAL_RCC_GPIOE_CLK_ENABLE();
    }
#endif
#ifdef GPIOH
    else if (port == GPIOH) {
        __HAL_RCC_GPIOH_CLK_ENABLE();
    }
#endif
}

static void Game2_InitBt4(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    Game2_EnableGpioClock(GAME2_BT4_PORT);

    GPIO_InitStruct.Pin = GAME2_BT4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GAME2_BT4_PORT, &GPIO_InitStruct);

    g2.bt4_raw_last_held = Game2_IsButton4Held();
    g2.bt4_stable_held = g2.bt4_raw_last_held;
    g2.bt4_last_held = g2.bt4_stable_held;
    g2.bt4_pressed = 0U;
    g2.bt4_last_change_tick = HAL_GetTick();
}

static void Game2_RGB_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    Game2_EnableGpioClock(GAME2_RGB_R_PORT);
    Game2_EnableGpioClock(GAME2_RGB_G_PORT);
    Game2_EnableGpioClock(GAME2_RGB_B_PORT);

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    GPIO_InitStruct.Pin = GAME2_RGB_R_PIN;
    HAL_GPIO_Init(GAME2_RGB_R_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GAME2_RGB_G_PIN;
    HAL_GPIO_Init(GAME2_RGB_G_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GAME2_RGB_B_PIN;
    HAL_GPIO_Init(GAME2_RGB_B_PORT, &GPIO_InitStruct);

    Game2_LedAllOff();
}

static void Game2_LedAllOff(void)
{
    Game2_RGB_Set(0U, 0U, 0U);
}

static void Game2_LedSetNormal(void)
{
    Game2_RGB_Set(0U, 1U, 0U);
}

static void Game2_LedSetMidHp(void)
{
    Game2_RGB_Set(1U, 1U, 0U);
}

static void Game2_LedSetCriticalHp(uint32_t now)
{
    if (((now / GAME2_LOW_HP_FLASH_PHASE_MS) & 1U) == 0U) {
        Game2_RGB_Set(1U, 0U, 0U);
    } else {
        Game2_RGB_Set(0U, 0U, 0U);
    }
}

static void Game2_LedSetInjury(uint32_t now)
{
    uint32_t elapsed = now - g2.injury_led_start_tick;
    if (((elapsed / GAME2_INJURY_FLASH_PHASE_MS) & 1U) == 0U) {
        Game2_RGB_Set(1U, 0U, 0U);
    } else {
        Game2_RGB_Set(0U, 0U, 0U);
    }
}

static void Game2_LedStartGemFlash(Game2GemType type)
{
    uint32_t now = HAL_GetTick();
    g2.gem_led_type = type;
    g2.gem_led_start_tick = now;
    g2.gem_led_until = now + GAME2_LED_FLASH_MS;
}

static void Game2_LedSetGemColour(Game2GemType type)
{
    if (type == GAME2_GEM_RED) {
        Game2_RGB_Set(1U, 0U, 0U);
    } else if (type == GAME2_GEM_BLUE) {
        Game2_RGB_Set(0U, 0U, 1U);
    } else if (type == GAME2_GEM_GREEN) {
        Game2_RGB_Set(0U, 1U, 0U);
    } else {
        Game2_RGB_Set(1U, 1U, 1U);
    }
}

static void Game2_LedSetGemFlash(uint32_t now)
{
    uint32_t elapsed = now - g2.gem_led_start_tick;
    uint32_t phase = elapsed / GAME2_LED_FLASH_PHASE_MS;

    if (phase >= 4U || (phase & 1U) != 0U) {
        Game2_RGB_Set(0U, 0U, 0U);
        return;
    }

    Game2_LedSetGemColour(g2.gem_led_type);
}

static void Game2_LedUpdate(void)
{
    uint32_t now = HAL_GetTick();

    if (g2.player.hp <= 0 || g2.state == GAME2_STATE_GAME_OVER) {
        PWM_SetDuty(&pwm_cfg, 50);
        if (g2.injury_led_until != 0U &&
            (now - g2.injury_led_start_tick) < GAME2_INJURY_FLASH_MS) {
            Game2_LedSetInjury(now);
        } else {
            g2.injury_led_until = 0U;
            Game2_RGB_Set(1U, 0U, 0U);
        }
        return;
    }

    if (g2.injury_led_until != 0U) {
        if ((now - g2.injury_led_start_tick) < GAME2_INJURY_FLASH_MS) {
            Game2_LedSetInjury(now);
            return;
        }
        g2.injury_led_until = 0U;
    }

    if (g2.gem_led_until != 0U) {
        if ((now - g2.gem_led_start_tick) < GAME2_LED_FLASH_MS) {
            Game2_LedSetGemFlash(now);
            return;
        }
        g2.gem_led_until = 0U;
    }

    if (g2.player.hp == 1) {
        Game2_LedSetCriticalHp(now);
        PWM_SetDuty(&pwm_cfg, 90);
        return;
    }

    PWM_SetDuty(&pwm_cfg, 50);
    if (g2.player.hp >= 4) {
        Game2_LedSetNormal();
    } else if (g2.player.hp >= 2) {
        Game2_LedSetMidHp();
    } else {
        Game2_LedAllOff();
    }
}

/*
 * ============================================================================
 * Rendering
 * ============================================================================
 */
static void Game2_Render(void)
{
    if (g2.state == GAME2_STATE_COMPLETE) {
        Game2_RenderCompleteScreen();
        return;
    }
    if (g2.state == GAME2_STATE_ENCYCLOPEDIA) {
        Game2_RenderEncyclopediaScreen();
        return;
    }
    if (g2.state == GAME2_STATE_SETTLEMENT) {
        Game2_RenderSettlementScreen();
        return;
    }
    if (g2.state == GAME2_STATE_GAME_OVER) {
        Game2_RenderGameOverScreen();
        return;
    }

    g2.camera_x = (int)(g2.player.x + 4.0f) - (GAME2_SCREEN_W / 2);
    g2.camera_y = (int)(g2.player.y + 4.0f) - 124;

    if (g2.camera_x < 0) g2.camera_x = 0;
    if (g2.camera_y < 0) g2.camera_y = 0;

    int max_camera_x = GAME2_MAP_W * GAME2_TILE_SIZE - GAME2_SCREEN_W;
    int max_camera_y = GAME2_MAP_H * GAME2_TILE_SIZE - GAME2_SCREEN_H;
    if (g2.camera_x > max_camera_x) g2.camera_x = max_camera_x;
    if (g2.camera_y > max_camera_y) g2.camera_y = max_camera_y;

    LCD_Fill_Buffer(UI_BG);

    Game2_RenderMap();
    Game2_RenderGems();
    Game2_RenderBullets();
    Game2_RenderMonsters();
    Game2_RenderPlayer();
    Game2_RenderHud();

    if (g2.state == GAME2_STATE_PAUSED) {
        Game2_RenderPauseOverlay();
    }

    LCD_Refresh(&cfg0);
}

static void Game2_RenderMap(void)
{
    int start_x = g2.camera_x / GAME2_TILE_SIZE;
    int start_y = g2.camera_y / GAME2_TILE_SIZE;
    int end_x = start_x + 17;
    int end_y = start_y + 20;

    if (start_x < 0) start_x = 0;
    if (start_y < 0) start_y = 0;
    if (end_x >= GAME2_MAP_W) end_x = GAME2_MAP_W - 1;
    if (end_y >= GAME2_MAP_H) end_y = GAME2_MAP_H - 1;

    for (int gy = start_y; gy <= end_y; gy++) {
        for (int gx = start_x; gx <= end_x; gx++) {
            int sx = gx * GAME2_TILE_SIZE - g2.camera_x;
            int sy = gy * GAME2_TILE_SIZE - g2.camera_y;

            if (sy < GAME2_TOP_BAR_H || sy >= GAME2_BOTTOM_BAR_1_Y) {
                continue;
            }

            if (g2.cave[gy][gx]) {
                /* Chunky cave-brick wall: same tile data, only richer pixels. */
                Game2_DrawRectSafe(sx, sy, GAME2_TILE_SIZE, GAME2_TILE_SIZE, UI_WALL_BODY, 1U);
                Game2_DrawRectSafe(sx, sy, GAME2_TILE_SIZE, 1, UI_WALL_EDGE, 1U);
                Game2_DrawRectSafe(sx, sy, 1, GAME2_TILE_SIZE, UI_WALL_EDGE, 1U);
                Game2_DrawRectSafe(sx + 3, sy + 4, 5, 1, UI_MUTED, 1U);
                Game2_DrawRectSafe(sx + 9, sy + 10, 5, 1, UI_MUTED, 1U);
                if (((gx * 3 + gy) & 3) == 0) {
                    Game2_DrawPixelSafe(sx + 12, sy + 3, UI_PANEL_EDGE);
                }
            } else {
                /* Dark lane/floor detail, matching the pixel MOBA ground style. */
                if (((gx + gy) & 1) == 0) {
                    Game2_DrawPixelSafe(sx + 3, sy + 11, UI_FLOOR_DOT);
                    Game2_DrawPixelSafe(sx + 12, sy + 5, UI_FLOOR_DOT);
                }
                if (((gx * 5 + gy * 7) & 7) == 0) {
                    Game2_DrawPixelSafe(sx + 8, sy + 8, UI_MUTED);
                }
            }
        }
    }
}

static void Game2_RenderGems(void)
{
    uint32_t now = HAL_GetTick();

    for (int i = 0; i < GAME2_GEM_TOTAL; i++) {
        if (g2.gems[i].collected) {
            continue;
        }

        int sx = g2.gems[i].gx * GAME2_TILE_SIZE - g2.camera_x + 4;
        int sy = g2.gems[i].gy * GAME2_TILE_SIZE - g2.camera_y + 4;

        if (sy < GAME2_TOP_BAR_H || sy >= GAME2_BOTTOM_BAR_1_Y) {
            continue;
        }

        if (((now / 260U + (uint32_t)i) & 1U) != 0U) {
            Game2_DrawSparkle(sx + 4, sy - 2, UI_PANEL_EDGE);
        }
        Game2_DrawGemIcon(sx, sy, g2.gems[i].type, 0U);
    }
}

static void Game2_RenderMonsters(void)
{
    for (int i = 0; i < GAME2_MONSTER_MAX; i++) {
        Game2Monster *m = &g2.monsters[i];
        if (!m->active || !m->alive) {
            continue;
        }

        int sx = (int)m->x - g2.camera_x;
        int sy = (int)m->y - g2.camera_y;

        if (!Game2_IsOnScreenRect(sx, sy, 12, 12)) {
            continue;
        }
        if (sy < GAME2_TOP_BAR_H || sy >= GAME2_BOTTOM_BAR_1_Y) {
            continue;
        }

        if (m->type == MONSTER_PLANT) {
            /* Plant mage: leafy body + bright flower crown. */
            Game2_DrawRectSafe(sx + 1, sy + 5, 8, 6, C_GREEN, 1U);
            Game2_DrawRectSafe(sx + 3, sy + 2, 4, 4, UI_REWARD, 1U);
            Game2_DrawPixelSafe(sx + 2, sy + 1, UI_PANEL_EDGE);
            Game2_DrawPixelSafe(sx + 7, sy + 1, UI_PANEL_EDGE);
            Game2_DrawPixelSafe(sx + 2, sy + 6, UI_TEXT);
            Game2_DrawPixelSafe(sx + 7, sy + 6, UI_TEXT);
            Game2_DrawRectSafe(sx + 0, sy + 10, 3, 2, C_GREEN, 1U);
            Game2_DrawRectSafe(sx + 7, sy + 10, 3, 2, C_GREEN, 1U);
        } else if (m->type == MONSTER_SKELETON) {
            /* Skeleton guard: skull, ribs and tiny shield line. */
            Game2_DrawRectSafe(sx + 1, sy, 8, 7, UI_TEXT, 1U);
            Game2_DrawPixelSafe(sx + 3, sy + 3, UI_BG);
            Game2_DrawPixelSafe(sx + 7, sy + 3, UI_BG);
            Game2_DrawRectSafe(sx + 3, sy + 6, 4, 1, UI_BG, 1U);
            Game2_DrawRectSafe(sx + 2, sy + 8, 6, 3, UI_MUTED, 1U);
            Game2_DrawPixelSafe(sx + 2, sy + 9, UI_BG);
            Game2_DrawPixelSafe(sx + 5, sy + 9, UI_BG);
            Game2_DrawPixelSafe(sx + 8, sy + 9, UI_BG);
        } else {
            /* Hound: red body, raised head, orange eye/collar. */
            uint8_t body = m->is_fragment ? C_ORANGE : UI_HAZARD;
            Game2_DrawRectSafe(sx + 1, sy + 4, 10, 6, body, 1U);
            Game2_DrawRectSafe(sx + 8, sy + 2, 4, 4, body, 1U);
            Game2_DrawPixelSafe(sx + 10, sy + 3, UI_TEXT);
            Game2_DrawPixelSafe(sx + 11, sy + 1, UI_PANEL_EDGE);
            Game2_DrawRectSafe(sx + 1, sy + 10, 2, 3, UI_TEXT, 1U);
            Game2_DrawRectSafe(sx + 8, sy + 10, 2, 3, UI_TEXT, 1U);
            Game2_DrawPixelSafe(sx, sy + 5, UI_PANEL_EDGE);
        }

        Game2_DrawMonsterHealthBar(sx - 1, sy - 5, m->hp, m->max_hp);
    }
}

static void Game2_RenderBullets(void)
{
    for (int i = 0; i < GAME2_BULLET_MAX; i++) {
        if (!g2.bullets[i].active) {
            continue;
        }

        int sx = (int)g2.bullets[i].x - g2.camera_x;
        int sy = (int)g2.bullets[i].y - g2.camera_y;

        if (sy < GAME2_TOP_BAR_H || sy >= GAME2_BOTTOM_BAR_1_Y) {
            continue;
        }

        if (g2.bullets[i].from_player) {
            uint8_t colour = g_game2_enhanced_weapon_unlocked ? UI_ATTACK : UI_PLAYER_MAGIC;
            Game2_DrawPixelSafe(sx, sy - 2, colour);
            Game2_DrawPixelSafe(sx, sy + 2, colour);
            Game2_DrawPixelSafe(sx - 2, sy, colour);
            Game2_DrawPixelSafe(sx + 2, sy, colour);
            Game2_DrawRectSafe(sx - 1, sy - 1, 3, 3, colour, 1U);
        } else {
            Game2_DrawRectSafe(sx - 2, sy - 2, 5, 5, C_MAGENTA, 0U);
            Game2_DrawRectSafe(sx - 1, sy - 1, 3, 3, C_MAGENTA, 1U);
        }
    }
}

static void Game2_RenderPlayer(void)
{
    int sx = (int)g2.player.x - g2.camera_x;
    int sy = (int)g2.player.y - g2.camera_y;

    uint8_t body_colour = g_game2_enhanced_weapon_unlocked ? UI_ATTACK : UI_PLAYER_BODY;
    uint8_t accent_colour = g_game2_enhanced_weapon_unlocked ? UI_TEXT : UI_PLAYER_ACCENT;
    uint32_t now = HAL_GetTick();

    if (now < g2.player.attack_flash_until) {
        Game2_DrawRectSafe(sx - 8, sy - 8, 24, 24, UI_ATTACK, 0U);
        Game2_DrawSparkle(sx + 11, sy - 5, UI_ATTACK);
    }

    if (g2.player.shield_active) {
        Game2_DrawRectSafe(sx - 5, sy - 6, 18, 20, UI_PLAYER_MAGIC, 0U);
        Game2_DrawRectSafe(sx - 6, sy - 7, 20, 22, UI_PLAYER_BODY, 0U);
    }

    /* Pixel hero: body, head, eyes, shoulder pads and weapon hint. */
    Game2_DrawRectSafe(sx + 1, sy + 3, 6, 6, body_colour, 1U);
    Game2_DrawRectSafe(sx + 2, sy - 3, 5, 5, UI_TEXT, 1U);
    Game2_DrawRectSafe(sx + 1, sy - 4, 7, 2, accent_colour, 1U);
    Game2_DrawPixelSafe(sx + 3, sy - 1, UI_BG);
    Game2_DrawPixelSafe(sx + 6, sy - 1, UI_BG);
    Game2_DrawRectSafe(sx - 1, sy + 4, 2, 4, accent_colour, 1U);
    Game2_DrawRectSafe(sx + 7, sy + 4, 2, 4, accent_colour, 1U);
    Game2_DrawPixelSafe(sx + 2, sy + 9, UI_TEXT);
    Game2_DrawPixelSafe(sx + 6, sy + 9, UI_TEXT);

    if (g2.player.aim_dx >= 0.0f) {
        Game2_DrawTinySword(sx + 9, sy + 0, g_game2_enhanced_weapon_unlocked ? UI_ATTACK : UI_TEXT, 1U);
    } else {
        Game2_DrawTinySword(sx - 6, sy + 0, g_game2_enhanced_weapon_unlocked ? UI_ATTACK : UI_TEXT, 0U);
    }
}

static void Game2_RenderHud(void)
{
    char buf[64];
    uint32_t now = HAL_GetTick();

    Game2_DrawRectSafe(0, 0, GAME2_SCREEN_W, GAME2_TOP_BAR_H, UI_BG, 1U);
    Game2_DrawRectSafe(0, GAME2_TOP_BAR_H - 1, GAME2_SCREEN_W, 1, UI_PANEL_EDGE, 1U);
    Game2_DrawRectSafe(0, 1, GAME2_SCREEN_W, 1, UI_PANEL_SHADOW, 1U);

    LCD_printString("CAVE GEM", 4, 5, UI_PANEL_EDGE, 1U);
    for (int i = 0; i < GAME2_PLAYER_MAX_HP; i++) {
        Game2_DrawHeartIcon(76 + i * 11, 5, (uint8_t)(i < g2.player.hp));
    }

    if (g2.player.shield_active) {
        uint32_t left = (g2.player.shield_end_tick > now) ? ((g2.player.shield_end_tick - now + 999U) / 1000U) : 0U;
        sprintf(buf, "SH:%lus", (unsigned long)left);
        Game2_DrawShieldIcon(135, 4, 1U, 0U);
        LCD_printString(buf, 150, 5, UI_PLAYER_MAGIC, 1U);
    } else if (now < g2.player.shield_ready_tick) {
        uint32_t cd = (g2.player.shield_ready_tick - now + 999U) / 1000U;
        sprintf(buf, "CD:%lus", (unsigned long)cd);
        Game2_DrawShieldIcon(135, 4, 0U, 0U);
        LCD_printString(buf, 150, 5, UI_MUTED, 1U);
    } else {
        Game2_DrawShieldIcon(135, 4, 0U, 1U);
        LCD_printString("SH:OK", 150, 5, UI_PORTAL, 1U);
    }

    sprintf(buf, "%u/%u", g2.total_gems_collected, GAME2_GEM_TOTAL);
    Game2_DrawGemIcon(207, 5, GAME2_GEM_DIAMOND, 1U);
    LCD_printString(buf, 220, 5, UI_TEXT, 1U);

    Game2_DrawRectSafe(0, GAME2_BOTTOM_BAR_1_Y, GAME2_SCREEN_W, GAME2_SCREEN_H - GAME2_BOTTOM_BAR_1_Y, UI_BG, 1U);
    Game2_DrawRectSafe(0, GAME2_BOTTOM_BAR_1_Y, GAME2_SCREEN_W, 1, UI_PANEL_EDGE, 1U);
    Game2_DrawRectSafe(0, GAME2_BOTTOM_BAR_2_Y, GAME2_SCREEN_W, 1, UI_PANEL_SHADOW, 1U);

    const char *state_text = "EXPLORE";
    uint8_t state_colour = UI_PORTAL;
    if (g2.state == GAME2_STATE_BATTLE) {
        state_text = "BATTLE";
        state_colour = UI_HAZARD;
    } else if (g2.state == GAME2_STATE_PAUSED) {
        state_text = "PAUSE";
        state_colour = UI_PANEL_EDGE;
    }

    LCD_printString(state_text, 4, GAME2_BOTTOM_BAR_1_Y + 7, state_colour, 1U);

    if (g2.has_nearest_monster && g2.monsters[g2.last_nearest_monster].alive) {
        Game2Monster *m = &g2.monsters[g2.last_nearest_monster];
        const char *name = (m->type == MONSTER_PLANT) ? "PLANT" : ((m->type == MONSTER_SKELETON) ? "SKEL" : "HOUND");
        sprintf(buf, "%s HP:%d/%d", name, m->hp, m->max_hp);
        LCD_printString(buf, 70, GAME2_BOTTOM_BAR_1_Y + 7, UI_TEXT, 1U);
    } else {
        LCD_printString("BT2 PAUSE", 88, GAME2_BOTTOM_BAR_1_Y + 7, UI_TEXT, 1U);
    }

    LCD_printString("BT3 ATK/HOLD SHIELD   BT4 BOOK", 4, GAME2_BOTTOM_BAR_2_Y + 7, UI_MUTED, 1U);
}

static void Game2_RenderPauseOverlay(void)
{
    Game2_DrawPanel(20, 70, 200, 118, UI_PANEL, UI_PANEL_EDGE);
    LCD_printString("PAUSED", 78, 86, UI_PANEL_EDGE, 2U);
    Game2_DrawTinySword(62, 90, UI_ATTACK, 1U);
    Game2_DrawTinySword(166, 90, UI_ATTACK, 0U);
    LCD_printString("BT3 RESUME", 58, 118, UI_TEXT, 1U);
    LCD_printString("BT2 SHORT: MENU", 44, 138, UI_TEXT, 1U);
    LCD_printString("BT2 HOLD 3s: SCORE", 32, 158, UI_PLAYER_ACCENT, 1U);
}

static void Game2_RenderCompleteScreen(void)
{
    LCD_Fill_Buffer(UI_BG);
    Game2_DrawPanel(12, 38, 216, 178, UI_PANEL, UI_PANEL_EDGE);

    if (((HAL_GetTick() / 300U) & 1U) != 0U) {
        LCD_printString("Gem Collection Complete", 20, 78, UI_PANEL_EDGE, 1U);
        LCD_printString("COMPLETE", 54, 102, UI_PANEL_EDGE, 2U);
    }

    Game2_DrawSparkle(42, 58, UI_ATTACK);
    Game2_DrawSparkle(194, 66, UI_ATTACK);
    Game2_DrawSmallSword(204, 12);
    LCD_printString("Enhanced weapon", 42, 136, UI_TEXT, 1U);
    LCD_printString("unlocked", 78, 152, UI_TEXT, 1U);
    LCD_printString("BT3: Enter Game3", 38, 178, UI_PORTAL, 1U);
    LCD_printString("BT2: Pause", 72, 196, UI_TEXT, 1U);
    LCD_Refresh(&cfg0);
}

static void Game2_RenderEncyclopediaScreen(void)
{
    static const char *names[GAME2_GEM_TYPE_COUNT] = {
        "Ruby",
        "Sapphire",
        "Emerald",
        "Diamond"
    };
    static const uint8_t colours[GAME2_GEM_TYPE_COUNT] = {
        C_RED,
        C_BLUE,
        C_GREEN,
        C_WHITE
    };

    char buf[48];

    LCD_Fill_Buffer(UI_BG);
    Game2_DrawPanel(10, 20, 220, 218, UI_PANEL, UI_TEXT);
    LCD_printString("Gem Encyclopedia", 28, 34, UI_PANEL_EDGE, 1U);

    for (int i = 0; i < GAME2_GEM_TYPE_COUNT; i++) {
        int y = 64 + i * 36;
        Game2_DrawRectSafe(20, y - 4, 196, 25, (g2.gem_count[i] > 0U) ? UI_PANEL_SHADOW : UI_BG, 0U);
        Game2_DrawGemIcon(24, y, (Game2GemType)i, g2.gem_count[i] > 0U);
        sprintf(buf, "%s", names[i]);
        LCD_printString(buf, 48, y, colours[i], 1U);
        sprintf(buf, "%s  x%u", (g2.gem_count[i] > 0U) ? "COLLECTED" : "MISSING", g2.gem_count[i]);
        LCD_printString(buf, 118, y, (g2.gem_count[i] > 0U) ? UI_PORTAL : UI_MUTED, 1U);
    }

    sprintf(buf, "Total %u/%u", g2.total_gems_collected, GAME2_GEM_TOTAL);
    LCD_printString(buf, 76, 214, UI_TEXT, 1U);
    LCD_printString("BT4 BACK   BT2 PAUSE", 36, 250, UI_MUTED, 1U);
    LCD_Refresh(&cfg0);
}

static void Game2_RenderSettlementScreen(void)
{
    char buf[64];

    LCD_Fill_Buffer(UI_BG);
    Game2_DrawPanel(18, 42, 204, 176, UI_PANEL, UI_PANEL_EDGE);
    LCD_printString("SETTLEMENT", 54, 58, UI_PANEL_EDGE, 2U);

    sprintf(buf, "Collection: %u%%", g2.score_collection_percent);
    LCD_printString(buf, 44, 100, UI_TEXT, 1U);
    sprintf(buf, "Gem types : %u/%u", g2.score_gem_types, GAME2_GEM_TYPE_COUNT);
    LCD_printString(buf, 44, 120, UI_TEXT, 1U);
    sprintf(buf, "HP left   : %d/%d", g2.player.hp, GAME2_PLAYER_MAX_HP);
    LCD_printString(buf, 44, 140, UI_TEXT, 1U);
    sprintf(buf, "Score    : %lu", (unsigned long)g2.score);
    LCD_printString(buf, 44, 166, UI_PORTAL, 1U);
    LCD_printString("BT2/BT3 MENU", 68, 196, UI_MUTED, 1U);
    LCD_Refresh(&cfg0);
}

static void Game2_RenderGameOverScreen(void)
{
    char buf[48];
    uint32_t elapsed = HAL_GetTick() - g2.state_start_tick;
    uint8_t pulse = ((elapsed / 180U) % 2U) ? UI_PANEL_EDGE : UI_ATTACK;
    uint8_t title_colour = ((elapsed / 260U) % 2U) ? UI_HAZARD : UI_ATTACK;

    LCD_Fill_Buffer(UI_BG);

    /* Safe framed layout: every text line stays inside the 240 x 280 screen. */
    Game2_DrawRectSafe(8, 12, 224, 256, UI_PANEL_SHADOW, 1U);
    Game2_DrawRectSafe(10, 10, 220, 256, UI_PANEL, 1U);
    Game2_DrawRectSafe(10, 10, 220, 256, pulse, 0U);
    Game2_DrawRectSafe(14, 14, 212, 248, UI_MUTED, 0U);

    /* Pixel warning emblem. */
    Game2_DrawRectSafe(103, 30, 34, 28, UI_HAZARD, 1U);
    Game2_DrawRectSafe(107, 24, 26, 12, UI_HAZARD, 1U);
    Game2_DrawRectSafe(111, 34, 6, 6, UI_BG, 1U);
    Game2_DrawRectSafe(123, 34, 6, 6, UI_BG, 1U);
    Game2_DrawRectSafe(114, 48, 12, 3, UI_BG, 1U);
    Game2_DrawPixelSafe(108, 58, UI_ATTACK);
    Game2_DrawPixelSafe(131, 58, UI_ATTACK);
    Game2_DrawSparkle(86, 34, UI_ATTACK);
    Game2_DrawSparkle(151, 42, UI_PANEL_EDGE);

    /* No off-screen animation here: prevents text leaking outside the LCD. */
    LCD_printString("GAME", 66, 70, title_colour, 2U);
    LCD_printString("OVER", 66, 100, title_colour, 2U);

    if (elapsed >= 420U) {
        Game2_DrawPanel(28, 138, 184, 86, UI_BG, UI_PANEL_EDGE);

        LCD_printString("RESULT", 88, 148, UI_PANEL_EDGE, 1U);

        sprintf(buf, "GEMS  %u%%", g2.score_collection_percent);
        LCD_printString(buf, 48, 170, UI_TEXT, 1U);

        sprintf(buf, "TYPES %u/%u", g2.score_gem_types, GAME2_GEM_TYPE_COUNT);
        LCD_printString(buf, 48, 188, UI_PLAYER_MAGIC, 1U);

        sprintf(buf, "HP    %d/%d", g2.player.hp, GAME2_PLAYER_MAX_HP);
        LCD_printString(buf, 48, 206, UI_HAZARD, 1U);
    }

    if (elapsed >= 720U) {
        Game2_DrawRectSafe(52, 230, 136, 20, UI_PANEL_SHADOW, 1U);
        Game2_DrawRectSafe(50, 228, 136, 20, UI_BG, 1U);
        Game2_DrawRectSafe(50, 228, 136, 20, UI_PORTAL, 0U);
        sprintf(buf, "SCORE %lu", (unsigned long)g2.score);
        LCD_printString(buf, 66, 234, UI_PORTAL, 1U);
    }

    if (elapsed >= 1000U) {
        LCD_printString("BT2/BT3 MENU", 62, 254, UI_MUTED, 1U);
    }

    LCD_Refresh(&cfg0);
}



static void Game2_DrawSmallSword(int x, int y)
{
    Game2_DrawRectSafe(x + 7, y + 0, 4, 22, UI_ATTACK, 1U);
    Game2_DrawPixelSafe(x + 8, y - 1, UI_TEXT);
    Game2_DrawPixelSafe(x + 9, y - 1, UI_TEXT);
    Game2_DrawRectSafe(x + 3, y + 18, 12, 3, UI_ATTACK, 1U);
    Game2_DrawRectSafe(x + 8, y + 21, 2, 8, UI_WALL_BODY, 1U);
    Game2_DrawPixelSafe(x + 7, y + 29, UI_ATTACK);
    Game2_DrawPixelSafe(x + 10, y + 29, UI_ATTACK);
}

static void Game2_DrawPanel(int x, int y, int w, int h, uint8_t fill, uint8_t border)
{
    Game2_DrawRectSafe(x + 3, y + 3, w, h, UI_PANEL_SHADOW, 1U);
    Game2_DrawRectSafe(x, y, w, h, fill, 1U);
    Game2_DrawRectSafe(x, y, w, h, border, 0U);
    Game2_DrawRectSafe(x + 2, y + 2, w - 4, h - 4, UI_MUTED, 0U);
    Game2_DrawPixelSafe(x + 4, y + 4, UI_PANEL_EDGE);
    Game2_DrawPixelSafe(x + w - 5, y + 4, UI_PANEL_EDGE);
    Game2_DrawPixelSafe(x + 4, y + h - 5, UI_PANEL_EDGE);
    Game2_DrawPixelSafe(x + w - 5, y + h - 5, UI_PANEL_EDGE);
}

static void Game2_DrawHeartIcon(int x, int y, uint8_t filled)
{
    uint8_t c = filled ? UI_HAZARD : UI_MUTED;
    Game2_DrawPixelSafe(x + 1, y + 0, c);
    Game2_DrawPixelSafe(x + 4, y + 0, c);
    Game2_DrawRectSafe(x, y + 1, 6, 3, c, 1U);
    Game2_DrawRectSafe(x + 1, y + 4, 4, 2, c, 1U);
    Game2_DrawRectSafe(x + 2, y + 6, 2, 1, c, 1U);
    if (!filled) {
        Game2_DrawPixelSafe(x + 2, y + 2, UI_BG);
        Game2_DrawPixelSafe(x + 3, y + 3, UI_BG);
    }
}

static void Game2_DrawTinySword(int x, int y, uint8_t colour, uint8_t facing_right)
{
    if (facing_right) {
        Game2_DrawPixelSafe(x + 0, y + 6, UI_WALL_BODY);
        Game2_DrawRectSafe(x + 1, y + 5, 2, 2, UI_ATTACK, 1U);
        Game2_DrawPixelSafe(x + 3, y + 4, colour);
        Game2_DrawPixelSafe(x + 4, y + 3, colour);
        Game2_DrawPixelSafe(x + 5, y + 2, colour);
        Game2_DrawPixelSafe(x + 6, y + 1, UI_TEXT);
    } else {
        Game2_DrawPixelSafe(x + 6, y + 6, UI_WALL_BODY);
        Game2_DrawRectSafe(x + 4, y + 5, 2, 2, UI_ATTACK, 1U);
        Game2_DrawPixelSafe(x + 3, y + 4, colour);
        Game2_DrawPixelSafe(x + 2, y + 3, colour);
        Game2_DrawPixelSafe(x + 1, y + 2, colour);
        Game2_DrawPixelSafe(x + 0, y + 1, UI_TEXT);
    }
}

static void Game2_DrawSparkle(int x, int y, uint8_t colour)
{
    Game2_DrawPixelSafe(x, y - 2, colour);
    Game2_DrawPixelSafe(x, y + 2, colour);
    Game2_DrawPixelSafe(x - 2, y, colour);
    Game2_DrawPixelSafe(x + 2, y, colour);
    Game2_DrawPixelSafe(x, y, UI_TEXT);
}

static void Game2_DrawShieldIcon(int x, int y, uint8_t active, uint8_t ready)
{
    uint8_t c = active ? UI_PLAYER_MAGIC : (ready ? UI_PORTAL : UI_MUTED);
    Game2_DrawRectSafe(x + 2, y, 7, 2, c, 1U);
    Game2_DrawRectSafe(x + 1, y + 2, 9, 4, c, 0U);
    Game2_DrawRectSafe(x + 3, y + 6, 5, 2, c, 1U);
    Game2_DrawPixelSafe(x + 5, y + 8, c);
}

static void Game2_DrawMonsterHealthBar(int sx, int sy, int hp, int max_hp)
{
    if (max_hp <= 0) {
        return;
    }

    Game2_DrawRectSafe(sx, sy, 14, 4, UI_BG, 1U);
    Game2_DrawRectSafe(sx, sy, 14, 4, UI_TEXT, 0U);
    int w = (hp * 12) / max_hp;
    if (w < 0) w = 0;
    if (w > 12) w = 12;
    Game2_DrawRectSafe(sx + 1, sy + 1, 12, 2, UI_HAZARD, 1U);
    Game2_DrawRectSafe(sx + 1, sy + 1, w, 2, UI_PORTAL, 1U);
}

static void Game2_DrawGemIcon(int x, int y, Game2GemType type, uint8_t collected)
{
    uint8_t colour = C_RED;
    if (type == GAME2_GEM_BLUE) colour = C_BLUE;
    else if (type == GAME2_GEM_GREEN) colour = C_GREEN;
    else if (type == GAME2_GEM_DIAMOND) colour = UI_TEXT;

    if (!collected) {
        colour = (type == GAME2_GEM_DIAMOND) ? UI_MUTED : colour;
    }

    Game2_DrawPixelSafe(x + 4, y, UI_TEXT);
    Game2_DrawRectSafe(x + 2, y + 1, 5, 2, colour, 1U);
    Game2_DrawRectSafe(x + 1, y + 3, 7, 3, colour, 1U);
    Game2_DrawRectSafe(x + 2, y + 6, 5, 2, colour, 1U);
    Game2_DrawPixelSafe(x + 4, y + 8, colour);

    Game2_DrawPixelSafe(x + 2, y + 3, UI_TEXT);
    Game2_DrawPixelSafe(x + 6, y + 5, UI_BG);
    if (type == GAME2_GEM_DIAMOND) {
        Game2_DrawPixelSafe(x + 4, y + 3, UI_PLAYER_MAGIC);
    }
}

static int Game2_IsOnScreenRect(int x, int y, int w, int h)
{
    if (x + w < 0) return 0;
    if (y + h < 0) return 0;
    if (x >= GAME2_SCREEN_W) return 0;
    if (y >= GAME2_SCREEN_H) return 0;
    return 1;
}

static void Game2_DrawPixelSafe(int x, int y, uint8_t colour)
{
    if (x < 0 || y < 0 || x >= GAME2_SCREEN_W || y >= GAME2_SCREEN_H) {
        return;
    }
    LCD_Set_Pixel((uint16_t)x, (uint16_t)y, colour);
}

static void Game2_DrawRectSafe(int x, int y, int w, int h, uint8_t colour, uint8_t fill)
{
    if (w <= 0 || h <= 0) {
        return;
    }
    if (!Game2_IsOnScreenRect(x, y, w, h)) {
        return;
    }

    if (x >= 0 && y >= 0 && x + w <= GAME2_SCREEN_W && y + h <= GAME2_SCREEN_H) {
        LCD_Draw_Rect((uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h, colour, fill);
        return;
    }

    int x0 = x;
    int y0 = y;
    int x1 = x + w - 1;
    int y1 = y + h - 1;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= GAME2_SCREEN_W) x1 = GAME2_SCREEN_W - 1;
    if (y1 >= GAME2_SCREEN_H) y1 = GAME2_SCREEN_H - 1;

    if (fill) {
        for (int py = y0; py <= y1; py++) {
            for (int px = x0; px <= x1; px++) {
                LCD_Set_Pixel((uint16_t)px, (uint16_t)py, colour);
            }
        }
    } else {
        for (int px = x0; px <= x1; px++) {
            Game2_DrawPixelSafe(px, y0, colour);
            Game2_DrawPixelSafe(px, y1, colour);
        }
        for (int py = y0; py <= y1; py++) {
            Game2_DrawPixelSafe(x0, py, colour);
            Game2_DrawPixelSafe(x1, py, colour);
        }
    }
}
