#include "Game_3.h"
#include "InputHandler.h"
#include "Menu.h"
#include "LCD.h"
#include "PWM.h"
#include "Buzzer.h"
#include "Joystick.h"
#include "stm32l4xx_hal.h"
#include <stdio.h>
#include "Utils.h"

/* Last Echo - Game 3
 *
 * A MOBA-inspired final battle game for the Nucleo platform.
 * The player pushes with allied minions, defeats staged bosses,
 * and destroys the enemy crystal to win.
 *
 * Gameplay values are kept as constants so I can tune ranges,
 * cooldowns, respawn time and boss difficulty without changing
 * the main combat logic.
 */

extern ST7789V2_cfg_t cfg0;
extern PWM_cfg_t pwm_cfg;
extern Buzzer_cfg_t buzzer_cfg;
extern Joystick_cfg_t joystick_cfg;
extern Joystick_t joystick_data;

#define GAME3_FRAME_TIME_MS      30

#define SCREEN_W                 240
#define SCREEN_H                 240
#define WORLD_WIDTH              840

#define BATTLEFIELD_Y            34
#define BATTLEFIELD_H            156
#define ROAD_Y                   108
#define ROAD_H                   26
#define HUD_BOTTOM_Y             202

#define PLAYER_MIN_X             36
#define PLAYER_MAX_X             (WORLD_WIDTH - 36)
#define PLAYER_START_X           88
#define PLAYER_Y_POS             118

#define FRIEND_TOWER_X           34
#define FRIEND_TOWER_Y           103
#define FOUNTAIN_X               14
#define FOUNTAIN_Y               122
#define FOUNTAIN_RANGE           40
#define FOUNTAIN_HEAL_INTERVAL   700
#define FOUNTAIN_FLASH_MS        220
#define RECALL_BUTTON_GPIO_PORT  GPIOC
#define RECALL_BUTTON_GPIO_PIN   GPIO_PIN_4
#define RECALL_CAST_MS           2000
#define RECALL_SPEED_BOOST_MS    3500
#define RECALL_NORMAL_SPEED      3
#define RECALL_BOOST_SPEED       6
#define COL_WATER                COL_PLAYER

#define MINI_BOSS_1_X            505
#define MINI_BOSS_1_Y            88
#define MINI_BOSS_2_X            555
#define MINI_BOSS_2_Y            142
#define ENEMY_TOWER_X            635
#define ENEMY_TOWER_Y            103
#define FINAL_BOSS_X             715
#define FINAL_BOSS_Y             114
#define CRYSTAL_X                780
#define CRYSTAL_Y                104

#define WARRIOR_ATTACK_RANGE     30
#define MAGE_ATTACK_RANGE        40
#define ARCHER_ATTACK_RANGE      52
#define ATTACK_EFFECT_MS         260

#define WARRIOR_ATTACK_CD        650
#define MAGE_ATTACK_CD           850
#define ARCHER_ATTACK_CD         700

#define WARRIOR_SKILL_CD         8000
#define MAGE_SKILL_CD            12000
#define ARCHER_SKILL_CD          10000
#define ARCHER_SKILL_MS          3000
#define MAGE_FREEZE_MS           1800
#define MAGE_SLOW_MS             500
#define MAGE_SKILL_RANGE         54
#define EXECUTE_THRESHOLD_PCT    18
#define EXECUTE_PERCENT          14

#define MINI_BOSS_ATTACK_RANGE   42
#define MINI_BOSS_SHOT_INTERVAL  1600
#define FINAL_BOSS_ATTACK_RANGE  52
#define FINAL_BOSS_SHOT_INTERVAL 1400
#define TOWER_ATTACK_RANGE       34
#define TOWER_SHOT_INTERVAL      1800
#define ENEMY_SHOT_SPEED         4

#define MAX_ENEMY_PROJECTILES    10
#define PLAYER_FREEZE_MS         700
#define PLAYER_SLOW_MS           1300
#define PLAYER_SLOW_SPEED        1

#define MINI_BOSS_1_P2_PCT       65
#define MINI_BOSS_1_P3_PCT       30
#define MINI_BOSS_2_P2_PCT       65
#define MINI_BOSS_2_P3_PCT       30
#define FINAL_BOSS_P2_PCT        70
#define FINAL_BOSS_P3_PCT        35

#define MINI_BOSS_1_CD_P1        1100
#define MINI_BOSS_1_CD_P2        800
#define MINI_BOSS_1_CD_P3        560

#define MINI_BOSS_2_CD_P1        1500
#define MINI_BOSS_2_CD_P2        1150
#define MINI_BOSS_2_CD_P3        900

#define FINAL_BOSS_CD_P1         1250
#define FINAL_BOSS_CD_P2         900
#define FINAL_BOSS_CD_P3         620

#define FINAL_BOSS_AOE_INTERVAL  3000
#define FINAL_BOSS_AOE_RANGE     56
#define FINAL_BOSS_AOE_DAMAGE    2

#define PROJECTILE_TTL_MS        2600

#define PLAYER_HIT_FLASH_MS      220
#define TARGET_HIT_FLASH_MS      220

#define MAX_PLAYER_MINIONS       9
#define MAX_ENEMY_MINIONS        9
#define MINION_SPAWN_INTERVAL    3000
#define MINION_MOVE_SPEED        1
#define MINION_ATTACK_RANGE      14
#define MINION_ATTACK_INTERVAL   1200
#define PLAYER_MINION_SPAWN_X    125
#define ENEMY_MINION_SPAWN_X     610
#define MINION_Y_POS             144
#define PLAYER_MAX_LEVEL          4
#define EXP_LEVEL_2               7
#define EXP_LEVEL_3               18
#define EXP_LEVEL_4               34
#define EXP_MINION_NORMAL         1
#define EXP_MINION_HEAVY          2
#define EXP_MINI_BOSS             5
#define EXP_FINAL_BOSS            7
#define LEVEL_FLASH_MS            700

#define PLAYER_RESPAWN_L1_MS      3000
#define PLAYER_RESPAWN_L2_MS      4000
#define PLAYER_RESPAWN_L3_MS      5000
#define PLAYER_RESPAWN_L4_MS      6000
#define PLAYER_REVIVE_BOOST_MS    1500
#define PLAYER_REVIVE_FLASH_MS    900

#define FRIEND_TOWER_MAX_HP       16
#define FRIEND_CRYSTAL_X          8
#define FRIEND_CRYSTAL_Y          96
#define FRIEND_CRYSTAL_MAX_HP     14

#define SEVENSEG_COMMON_ANODE     0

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

#define COL_TEXT                 1
#define COL_ENEMY                2
#define COL_GOOD                 3
#define COL_PLAYER               4
#define COL_TOWER                5
#define COL_ATTACK               6
#define COL_HIT_FLASH            7

#ifndef COL_DARK_RED
#define COL_DARK_RED            8
#endif
#ifndef COL_DARK_GREEN
#define COL_DARK_GREEN          9
#endif
#ifndef COL_ORANGE
#define COL_ORANGE              11
#endif
#ifndef COL_PURPLE
#define COL_PURPLE              12
#endif
#ifndef COL_TEAL
#define COL_TEAL                13
#endif
#ifndef COL_BROWN
#define COL_BROWN               14
#endif
#ifndef COL_GREY
#define COL_GREY                15
#endif

#ifndef PLAYER_HEAL_CD_MS
#define PLAYER_HEAL_CD_MS       30000U
#endif
#ifndef PLAYER_HEAL_AMOUNT
#define PLAYER_HEAL_AMOUNT      2U
#endif
#ifndef PLAYER_HEAL_EFFECT_MS
#define PLAYER_HEAL_EFFECT_MS   900U
#endif
#ifndef PLAYER_HEAL_TRIGGER_MISSING_HP
#define PLAYER_HEAL_TRIGGER_MISSING_HP 2U
#endif

#ifndef COL_ICE
#define COL_ICE                 1
#endif
#ifndef COL_ICE_LIGHT
#define COL_ICE_LIGHT           1
#endif
#ifndef COL_ICE_SHADE
#define COL_ICE_SHADE           15
#endif
#ifndef COL_ICE_HIGHLIGHT
#define COL_ICE_HIGHLIGHT       1
#endif

#define COL_MAGE                 8

typedef enum {
    PS_WELCOME = 0,
    PS_MODE_SELECT,
    PS_TUTORIAL,
    PS_HERO_SELECT,
    PS_BATTLE,
    PS_RESULT,
    PS_EXIT
} PixelSiegeState;

typedef enum {
    MODE_BATTLE = 0,
    MODE_TUTORIAL
} PixelSiegeMode;

typedef enum {
    HERO_ARCHER = 0,
    HERO_MAGE,
    HERO_WARRIOR
} HeroType;

typedef enum {
    STAGE_MINI_BOSSES = 0,
    STAGE_TOWER,
    STAGE_FINAL_BOSS,
    STAGE_CRYSTAL,
    STAGE_COMPLETE
} BattleStage;

typedef enum {
    TARGET_NONE = 0,
    TARGET_ENEMY_MINION,
    TARGET_MINI_BOSS_1,
    TARGET_MINI_BOSS_2,
    TARGET_TOWER,
    TARGET_FINAL_BOSS,
    TARGET_CRYSTAL
} TargetType;

typedef enum {
    EFFECT_NONE = 0,
    EFFECT_WARRIOR,
    EFFECT_MAGE,
    EFFECT_ARCHER
} AttackEffectType;

typedef enum {
    BOSS_KIND_MINI_RAPID = 0,
    BOSS_KIND_MINI_CONTROL,
    BOSS_KIND_FINAL
} BossKind;

typedef enum {
    BOSS_PHASE_1 = 0,
    BOSS_PHASE_2,
    BOSS_PHASE_3
} BossPhase;

typedef enum {
    PROJ_EFFECT_NONE = 0,
    PROJ_EFFECT_PLAYER_SLOW,
    PROJ_EFFECT_PLAYER_FREEZE,
    PROJ_EFFECT_MINION_SLOW,
    PROJ_EFFECT_MINION_FREEZE
} ProjectileEffect;

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t hp;
    uint8_t max_hp;
    uint8_t atk;
} SimpleHero;

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t hp;
    uint8_t max_hp;
    uint8_t atk;
    uint8_t alive;
    uint16_t range;
    uint32_t last_attack_tick;
    uint32_t hit_flash_until_tick;
    uint32_t freeze_until_tick;
    BossKind kind;
    BossPhase phase;
    uint32_t last_phase_tick;
    uint32_t last_special_tick;
} EnemyBoss;

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t hp;
    uint8_t max_hp;
    uint8_t alive;
    uint16_t range;
    uint32_t last_attack_tick;
    uint32_t hit_flash_until_tick;
} EnemyTowerLike;

typedef struct {
    uint8_t active;
    int16_t x;
    int16_t y;
    int8_t vx;
    int8_t vy;
    uint8_t colour;
    uint8_t damage;
    uint8_t target_type;
    int8_t target_index;
    ProjectileEffect effect;
    uint32_t effect_until_tick;
    uint32_t expire_tick;
} SimpleProjectile;

typedef struct {
    uint8_t active;
    uint8_t kind;
    int16_t x;
    int16_t y;
    uint8_t hp;
    uint8_t max_hp;
    uint8_t atk;
    uint32_t last_attack_tick;
    uint32_t freeze_until_tick;
    uint32_t slow_until_tick;
    uint32_t hit_flash_until_tick;
} SimpleMinion;

typedef struct {
    uint32_t until_tick;
    char text[20];
    uint8_t colour;
    uint8_t damage;
} Feedback;

typedef struct {
    uint8_t active;
    AttackEffectType type;
    uint8_t variant;
    int16_t start_x;
    int16_t end_x;
    int16_t y;
    uint32_t start_tick;
    uint32_t until_tick;
} AttackEffect;

typedef struct {
    TargetType type;
    int8_t index;
    int16_t x;
} AttackTarget;

typedef struct {
    PixelSiegeState state;
    PixelSiegeMode mode_selection;
    HeroType selected_hero;
    BattleStage stage;
    Direction last_direction;

    uint32_t state_tick;
    uint32_t last_player_spawn_tick;
    uint32_t last_enemy_spawn_tick;
    uint32_t last_player_attack_tick;
    uint32_t last_player_skill_tick;
    uint32_t last_player_heal_tick;
    uint32_t player_heal_effect_until_tick;
    uint32_t player_skill_active_until_tick;
    uint32_t player_hit_flash_until_tick;
    uint32_t player_freeze_until_tick;
    uint32_t player_slow_until_tick;
    uint32_t last_fountain_heal_tick;
    uint32_t fountain_flash_until_tick;
    uint32_t recall_start_tick;
    uint32_t recall_speed_boost_until_tick;
    uint32_t recall_button_last_tick;
    uint8_t recall_active;
    uint8_t recall_button_was_pressed;
    uint8_t player_level;
    uint8_t player_exp;
    uint32_t level_flash_until_tick;
    uint8_t player_dead;
    uint32_t respawn_until_tick;

    uint8_t player_won;
    uint8_t combo_hits;
    int16_t camera_x;

    Feedback feedback;
    AttackEffect attack_effect;
    SimpleProjectile projectiles[MAX_ENEMY_PROJECTILES];
    SimpleHero player;

    EnemyBoss mini_boss_1;
    EnemyBoss mini_boss_2;
    EnemyBoss final_boss;

    EnemyTowerLike tower;
    EnemyTowerLike crystal;
    EnemyTowerLike friend_tower;
    EnemyTowerLike friend_crystal;

    SimpleMinion player_minions[MAX_PLAYER_MINIONS];
    SimpleMinion enemy_minions[MAX_ENEMY_MINIONS];
} PixelSiegeContext;

/* ---------- tutorial / render prototypes ---------- */
static void ps_draw_player_sprite(const PixelSiegeContext* ctx, uint8_t colour);
static void ps_render_attack_effect(const PixelSiegeContext* ctx);


/* ---------- battle / tutorial flow prototypes ---------- */
static void ps_setup_battle(PixelSiegeContext* ctx);
static void update_battle(PixelSiegeContext* ctx);
static void ps_render_world_background(const PixelSiegeContext* ctx);
static int16_t ps_world_to_screen_x(const PixelSiegeContext* ctx, int16_t world_x);
static void ps_tutorial_reset(void);
static uint8_t ps_tutorial_should_exit(void);


/* ---------- control prototypes ---------- */
static void ps_handle_player_heal(PixelSiegeContext* ctx, uint32_t now);


/* ---------- feature prototypes ---------- */
static uint8_t ps_boss_body_colour(const EnemyBoss* boss);
static uint8_t ps_boss_accent_colour(const EnemyBoss* boss);
static void ps_render_ice_base_screen(int16_t sx, int16_t y, int16_t w);
static void ps_render_boss_cast_effect(const EnemyBoss* boss, int16_t sx, int16_t y, uint8_t big);
static uint32_t ps_heal_remaining_ms(const PixelSiegeContext* ctx, uint32_t now);
static void ps_draw_plus(int16_t x, int16_t y, uint8_t colour);
static void ps_render_player_heal_effect(const PixelSiegeContext* ctx);
static void ps_render_heal_icon(const PixelSiegeContext* ctx);
static void ps_render_projectiles(const PixelSiegeContext* ctx);


/* ---------- forward declarations ---------- */
/* Most functions stay static in this file.
 * Keeping the declarations together makes the game loop easier to follow
 * while still allowing helper functions to be grouped by feature below.
 */
static int16_t ps_abs_i16(int16_t v);
static int16_t ps_clamp_i16(int16_t value, int16_t min_v, int16_t max_v);
static void ps_enter_state(PixelSiegeContext* ctx, PixelSiegeState next_state);
static void ps_fill_box(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t colour);
static uint8_t ps_random_damage(uint8_t base, uint8_t variance);
static int16_t ps_player_center_x(const PixelSiegeContext* ctx);
static int16_t ps_boss_center_x(const EnemyBoss* boss);
static int16_t ps_tower_center_x(const EnemyTowerLike* tower);
static int16_t ps_minion_center_x(const SimpleMinion* minion);
static uint8_t ps_in_circle_x(int16_t a, int16_t b, int16_t range);
static uint16_t ps_player_attack_range(const PixelSiegeContext* ctx);
static uint32_t ps_level_adjust_cd(const PixelSiegeContext* ctx, uint32_t base_cd);
static uint8_t ps_player_damage_bonus(const PixelSiegeContext* ctx);
static uint32_t ps_player_attack_cd(const PixelSiegeContext* ctx);
static uint32_t ps_player_skill_cd(const PixelSiegeContext* ctx);
static uint8_t ps_attack_ready(const PixelSiegeContext* ctx, uint32_t now);
static uint8_t ps_skill_ready(const PixelSiegeContext* ctx, uint32_t now);
static AttackEffectType ps_attack_effect_for_hero(const PixelSiegeContext* ctx);
static const char* ps_stage_name(BattleStage stage);
static int16_t ps_world_to_screen_x(const PixelSiegeContext* ctx, int16_t world_x);
static uint8_t ps_visible_world_x(const PixelSiegeContext* ctx, int16_t world_x, int16_t margin);
static void ps_update_camera(PixelSiegeContext* ctx);
static void ps_set_feedback(PixelSiegeContext* ctx, const char* text, uint8_t colour, uint8_t damage);
static void ps_reset_feedback(PixelSiegeContext* ctx);
static void ps_init_recall_button(void);
static uint8_t ps_recall_button_pressed(void);
static void ps_start_recall(PixelSiegeContext* ctx, uint32_t now);
static void ps_finish_recall(PixelSiegeContext* ctx, uint32_t now);
static void ps_update_recall_button(PixelSiegeContext* ctx, uint32_t now);
static void ps_update_recall(PixelSiegeContext* ctx, uint32_t now);
static void ps_startup_beep(void);
static void ps_confirm_beep(void);
static void ps_back_beep(void);
static void ps_hit_beep(void);
static void ps_skill_beep(void);
static void ps_win_beep(void);
static void ps_lose_beep(void);
static void ps_sevenseg_write_pin(GPIO_TypeDef* port, uint16_t pin, uint8_t on);
static void ps_sevenseg_set_segments(uint8_t pattern);
static void ps_sevenseg_show_digit(uint8_t digit);
static void ps_sevenseg_blank(void);
static void ps_init_sevenseg(void);
static void ps_update_sevenseg(const PixelSiegeContext* ctx, uint32_t now);
static void ps_clear_minion(SimpleMinion* minion);
static void ps_reset_minions(PixelSiegeContext* ctx);
static void ps_reset_attack_effect(PixelSiegeContext* ctx);
static void ps_clear_projectile(SimpleProjectile* projectile);
static void ps_reset_projectiles(PixelSiegeContext* ctx);
static void ps_setup_player(PixelSiegeContext* ctx);
static void ps_setup_objectives(PixelSiegeContext* ctx);
static void ps_setup_battle(PixelSiegeContext* ctx);
static void ps_update_stage_progress(PixelSiegeContext* ctx);
static int8_t ps_find_player_minion_in_range(const PixelSiegeContext* ctx, int16_t attacker_x, int16_t range);
static int8_t ps_find_enemy_minion_in_range(const PixelSiegeContext* ctx, int16_t attacker_x, int16_t range);
static AttackTarget ps_find_stage_target(const PixelSiegeContext* ctx, uint16_t range);
static AttackTarget ps_select_target(const PixelSiegeContext* ctx, uint8_t execute_priority);
static uint8_t ps_boss_hp_pct(const EnemyBoss* boss);
static BossPhase ps_phase_from_thresholds(uint8_t hp_pct, uint8_t p2_pct, uint8_t p3_pct);
static void ps_update_boss_phase(EnemyBoss* boss, uint32_t now);
static void ps_start_attack_effect(PixelSiegeContext* ctx, AttackEffectType type, uint8_t variant, int16_t target_x);
static void ps_render_attack_effect(const PixelSiegeContext* ctx);
static SimpleProjectile* ps_alloc_projectile(PixelSiegeContext* ctx);
static void ps_spawn_projectile_ex(PixelSiegeContext* ctx, int16_t from_x, int16_t from_y, int8_t vx, int8_t vy, uint8_t colour, uint8_t damage, uint8_t target_type, int8_t target_index, ProjectileEffect effect, uint32_t effect_until_tick, uint32_t now);
static void ps_spawn_projectile(PixelSiegeContext* ctx, int16_t from_x, int16_t from_y, uint8_t colour, uint8_t damage, uint8_t target_type, int8_t target_index, uint32_t now);
static void ps_damage_player_minion(SimpleMinion* target, uint8_t damage);
static uint8_t ps_boss_can_attack(const EnemyBoss* boss, uint32_t now);
static uint8_t ps_minion_can_move(const SimpleMinion* minion, uint32_t now);
static uint32_t ps_mini_boss_1_cd(const EnemyBoss* boss);
static uint32_t ps_mini_boss_2_cd(const EnemyBoss* boss);
static uint32_t ps_final_boss_cd(const EnemyBoss* boss);
static void ps_try_spawn_from_towerlike(PixelSiegeContext* ctx, EnemyTowerLike* tower, uint32_t now, uint32_t interval);
static void ps_try_spawn_mini_boss_1(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now);
static void ps_try_spawn_mini_boss_2(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now);
static void ps_apply_final_boss_aoe(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now);
static void ps_try_spawn_final_boss(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now);
static void ps_try_spawn_enemy_projectile(PixelSiegeContext* ctx, uint32_t now);
static void ps_apply_projectile_effect_to_player(PixelSiegeContext* ctx, const SimpleProjectile* projectile, uint32_t now);
static void ps_apply_projectile_effect_to_minion(SimpleMinion* minion, const SimpleProjectile* projectile);
static void ps_update_projectiles(PixelSiegeContext* ctx, uint32_t now);
static int8_t ps_find_free_player_minion_slot(const PixelSiegeContext* ctx);
static int8_t ps_find_free_enemy_minion_slot(const PixelSiegeContext* ctx);
static void ps_spawn_one_player_minion(PixelSiegeContext* ctx, uint8_t kind, int16_t x, int16_t y, uint32_t now);
static void ps_spawn_one_enemy_minion(PixelSiegeContext* ctx, uint8_t kind, int16_t x, int16_t y, uint32_t now);
static int16_t ps_player_wave_spawn_x(const PixelSiegeContext* ctx);
static int16_t ps_enemy_wave_spawn_x(const PixelSiegeContext* ctx);
static void ps_spawn_player_wave(PixelSiegeContext* ctx, uint32_t now);
static void ps_spawn_enemy_wave(PixelSiegeContext* ctx, uint32_t now);
static void ps_try_spawn_minions(PixelSiegeContext* ctx, uint32_t now);
static void ps_add_exp(PixelSiegeContext* ctx, uint8_t amount);
static uint8_t ps_exp_for_minion(const SimpleMinion* minion);
static void ps_damage_enemy_minion(PixelSiegeContext* ctx, SimpleMinion* target, uint8_t damage);
static void ps_damage_active_objective_from_minion(PixelSiegeContext* ctx, uint8_t damage, int16_t attacker_x);
static void ps_update_player_minions(PixelSiegeContext* ctx, uint32_t now);
static uint8_t ps_damage_friendly_objective_from_minion(PixelSiegeContext* ctx, uint8_t damage, int16_t attacker_x);
static void ps_update_enemy_minions(PixelSiegeContext* ctx, uint32_t now);
static void ps_update_fountain(PixelSiegeContext* ctx, uint32_t now);
static uint8_t ps_apply_damage_to_target(PixelSiegeContext* ctx, AttackTarget target, uint8_t damage);
static void ps_apply_attack_feedback(PixelSiegeContext* ctx, uint8_t crit, uint8_t damage);
static void ps_do_basic_attack(PixelSiegeContext* ctx, AttackTarget target);
static void ps_do_execute(PixelSiegeContext* ctx, AttackTarget target);
static void ps_do_archer_skill(PixelSiegeContext* ctx, uint32_t now);
static void ps_do_mage_skill(PixelSiegeContext* ctx, uint32_t now);
static void ps_handle_player_auto_attack(PixelSiegeContext* ctx, uint32_t now);
static void ps_handle_player_skill(PixelSiegeContext* ctx, uint32_t now);
static void ps_draw_hp_bar(int16_t x, int16_t y, uint16_t width, uint8_t hp, uint8_t max_hp, uint8_t border_colour, uint8_t fill_colour);
static void ps_draw_player_sprite(const PixelSiegeContext* ctx, uint8_t colour);
static void ps_draw_boss_sprite(const PixelSiegeContext* ctx, const EnemyBoss* boss, uint8_t colour, uint8_t big);
static void ps_draw_tower_sprite(const PixelSiegeContext* ctx, const EnemyTowerLike* tower, uint8_t colour);
static void ps_draw_crystal_sprite(const PixelSiegeContext* ctx, const EnemyTowerLike* crystal, uint8_t colour);
static void ps_draw_fountain(const PixelSiegeContext* ctx);
static void ps_render_world_background(const PixelSiegeContext* ctx);
static void render_feedback(const PixelSiegeContext* ctx);
static void ps_render_minion_bars(const PixelSiegeContext* ctx);
static void ps_draw_minion_sprite(const PixelSiegeContext* ctx, const SimpleMinion* minion, uint8_t colour, uint8_t enemy_side);
static void render_minions(const PixelSiegeContext* ctx);
static void ps_render_range_hint(const PixelSiegeContext* ctx);
static void ps_render_objective_marker(const PixelSiegeContext* ctx);
static uint32_t ps_skill_remaining_ms(const PixelSiegeContext* ctx, uint32_t now);
static void ps_render_skill_icon(const PixelSiegeContext* ctx);
static void ps_render_recall_effect(const PixelSiegeContext* ctx);
static void ps_render_speed_boost_effect(const PixelSiegeContext* ctx);
static void render_welcome(void);
static void render_mode_select(PixelSiegeContext* ctx);
static void render_tutorial(void);
static void render_hero_select(PixelSiegeContext* ctx);
static void render_battle(PixelSiegeContext* ctx);
static void render_result(PixelSiegeContext* ctx);
static uint32_t ps_respawn_ms(const PixelSiegeContext* ctx);
static void ps_start_respawn(PixelSiegeContext* ctx, uint32_t now);
static void ps_finish_respawn(PixelSiegeContext* ctx, uint32_t now);
static void update_mode_select(PixelSiegeContext* ctx);
static void update_hero_select(PixelSiegeContext* ctx);
static void update_battle(PixelSiegeContext* ctx);


/* ---------- helpers ---------- */

static int16_t ps_abs_i16(int16_t v) {
    return (v < 0) ? -v : v;
}

static int16_t ps_clamp_i16(int16_t value, int16_t min_v, int16_t max_v) {
    if (value < min_v) return min_v;
    if (value > max_v) return max_v;
    return value;
}

static void ps_enter_state(PixelSiegeContext* ctx, PixelSiegeState next_state) {
    ctx->state = next_state;
    ctx->state_tick = HAL_GetTick();
    ctx->last_direction = CENTRE;
}

static void ps_fill_box(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t colour) {
    LCD_Draw_Rect(x, y, w, h, colour, 1);
}

static uint8_t ps_random_damage(uint8_t base, uint8_t variance) {
    return base + (uint8_t)Random_U16(variance + 1);
}

static int16_t ps_player_center_x(const PixelSiegeContext* ctx) {
    return ctx->player.x + 8;
}

static int16_t ps_boss_center_x(const EnemyBoss* boss) {
    return boss->x + 10;
}

static int16_t ps_tower_center_x(const EnemyTowerLike* tower) {
    return tower->x + 10;
}

static int16_t ps_minion_center_x(const SimpleMinion* minion) {
    return minion->x + 6;
}

static uint8_t ps_in_circle_x(int16_t a, int16_t b, int16_t range) {
    return ps_abs_i16(a - b) <= range;
}

static uint16_t ps_player_attack_range(const PixelSiegeContext* ctx) {
    switch (ctx->selected_hero) {
        case HERO_ARCHER:  return ARCHER_ATTACK_RANGE;
        case HERO_MAGE:    return MAGE_ATTACK_RANGE;
        case HERO_WARRIOR:
        default:           return WARRIOR_ATTACK_RANGE;
    }
}

static uint32_t ps_level_adjust_cd(const PixelSiegeContext* ctx, uint32_t base_cd) {
    if (ctx->player_level >= 4) {
        return (base_cd * 75U) / 100U;
    }
    if (ctx->player_level >= 3) {
        return (base_cd * 88U) / 100U;
    }
    if (ctx->player_level >= 2) {
        return (base_cd * 100U) / 100U;
    }
    return (base_cd * 130U) / 100U;
}

static uint8_t ps_player_damage_bonus(const PixelSiegeContext* ctx) {
    if (ctx->player_level >= 4) return 2;
    if (ctx->player_level >= 3) return 1;
    return 0;
}

static uint32_t ps_player_attack_cd(const PixelSiegeContext* ctx) {
    uint32_t base_cd;

    switch (ctx->selected_hero) {
        case HERO_ARCHER:
            base_cd = (HAL_GetTick() < ctx->player_skill_active_until_tick) ? 350U : ARCHER_ATTACK_CD;
            break;
        case HERO_MAGE:
            base_cd = MAGE_ATTACK_CD;
            break;
        case HERO_WARRIOR:
        default:
            base_cd = WARRIOR_ATTACK_CD;
            break;
    }

    return ps_level_adjust_cd(ctx, base_cd);
}

static uint32_t ps_player_skill_cd(const PixelSiegeContext* ctx) {
    uint32_t base_cd;

    switch (ctx->selected_hero) {
        case HERO_ARCHER:
            base_cd = ARCHER_SKILL_CD;
            break;
        case HERO_MAGE:
            base_cd = MAGE_SKILL_CD;
            break;
        case HERO_WARRIOR:
        default:
            base_cd = WARRIOR_SKILL_CD;
            break;
    }

    return ps_level_adjust_cd(ctx, base_cd);
}

static uint8_t ps_attack_ready(const PixelSiegeContext* ctx, uint32_t now) {
    return (now - ctx->last_player_attack_tick) >= ps_player_attack_cd(ctx);
}

static uint8_t ps_skill_ready(const PixelSiegeContext* ctx, uint32_t now) {
    return (now - ctx->last_player_skill_tick) >= ps_player_skill_cd(ctx);
}

static AttackEffectType ps_attack_effect_for_hero(const PixelSiegeContext* ctx) {
    switch (ctx->selected_hero) {
        case HERO_ARCHER:  return EFFECT_ARCHER;
        case HERO_MAGE:    return EFFECT_MAGE;
        case HERO_WARRIOR:
        default:           return EFFECT_WARRIOR;
    }
}

static const char* ps_stage_name(BattleStage stage) {
    switch (stage) {
        case STAGE_MINI_BOSSES: return "Mini Bosses";
        case STAGE_TOWER:       return "Enemy Tower";
        case STAGE_FINAL_BOSS:  return "Final Boss";
        case STAGE_CRYSTAL:     return "Crystal";
        case STAGE_COMPLETE:    return "Complete";
        default:                return "";
    }
}

/* ---------- camera ---------- */

static int16_t ps_world_to_screen_x(const PixelSiegeContext* ctx, int16_t world_x) {
    return world_x - ctx->camera_x;
}

static uint8_t ps_visible_world_x(const PixelSiegeContext* ctx, int16_t world_x, int16_t margin) {
    int16_t sx = ps_world_to_screen_x(ctx, world_x);
    return (sx >= -margin && sx <= SCREEN_W + margin);
}

static void ps_update_camera(PixelSiegeContext* ctx) {
    int16_t desired = ctx->player.x - 75;
    ctx->camera_x = ps_clamp_i16(desired, 0, WORLD_WIDTH - SCREEN_W);
}

/* ---------- feedback / audio ---------- */

static void ps_set_feedback(PixelSiegeContext* ctx, const char* text, uint8_t colour, uint8_t damage) {
    snprintf(ctx->feedback.text, sizeof(ctx->feedback.text), "%s", text);
    ctx->feedback.colour = colour;
    ctx->feedback.damage = damage;
    ctx->feedback.until_tick = HAL_GetTick() + 500;
}

static void ps_reset_feedback(PixelSiegeContext* ctx) {
    ctx->feedback.until_tick = 0;
    ctx->feedback.text[0] = '\0';
    ctx->feedback.colour = COL_TEXT;
    ctx->feedback.damage = 0;
}

static void ps_skill_beep(void);
static void ps_confirm_beep(void);

static void ps_init_recall_button(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitStruct.Pin = RECALL_BUTTON_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(RECALL_BUTTON_GPIO_PORT, &GPIO_InitStruct);
}

static uint8_t ps_recall_button_pressed(void) {
    return HAL_GPIO_ReadPin(RECALL_BUTTON_GPIO_PORT, RECALL_BUTTON_GPIO_PIN) == GPIO_PIN_RESET;
}

static void ps_start_recall(PixelSiegeContext* ctx, uint32_t now) {
    if (ctx->recall_active) return;

    ctx->recall_active = 1;
    ctx->recall_start_tick = now;
    ps_set_feedback(ctx, "RECALL", COL_WATER, 0);
    ps_skill_beep();
}

static void ps_finish_recall(PixelSiegeContext* ctx, uint32_t now) {
    ctx->recall_active = 0;
    ctx->player.x = PLAYER_MIN_X;
    ctx->player.y = PLAYER_Y_POS;
    ctx->recall_speed_boost_until_tick = now + RECALL_SPEED_BOOST_MS;
    ctx->fountain_flash_until_tick = now + 500;
    ctx->player_hit_flash_until_tick = now + 260;
    ps_set_feedback(ctx, "HOME", COL_WATER, 0);
    ps_confirm_beep();
    ps_update_camera(ctx);
}

static void ps_update_recall_button(PixelSiegeContext* ctx, uint32_t now) {
    uint8_t pressed = ps_recall_button_pressed();

    if (pressed && !ctx->recall_button_was_pressed && (now - ctx->recall_button_last_tick) > 180U) {
        ctx->recall_button_last_tick = now;
        ps_start_recall(ctx, now);
    }

    ctx->recall_button_was_pressed = pressed;
}

static void ps_update_recall(PixelSiegeContext* ctx, uint32_t now) {
    if (!ctx->recall_active) return;

    if ((now - ctx->recall_start_tick) >= RECALL_CAST_MS) {
        ps_finish_recall(ctx, now);
    }
}

static void ps_startup_beep(void) {
    buzzer_tone(&buzzer_cfg, 1500, 30);
    HAL_Delay(40);
    buzzer_off(&buzzer_cfg);
}

static void ps_confirm_beep(void) {
    buzzer_tone(&buzzer_cfg, 1700, 25);
    HAL_Delay(20);
    buzzer_off(&buzzer_cfg);
}

static void ps_back_beep(void) {
    buzzer_tone(&buzzer_cfg, 900, 20);
    HAL_Delay(20);
    buzzer_off(&buzzer_cfg);
}

static void ps_hit_beep(void) {
    buzzer_tone(&buzzer_cfg, 1300, 25);
    HAL_Delay(15);
    buzzer_off(&buzzer_cfg);
}

static void ps_skill_beep(void) {
    buzzer_tone(&buzzer_cfg, 1900, 40);
    HAL_Delay(25);
    buzzer_off(&buzzer_cfg);
}

static void ps_win_beep(void) {
    buzzer_tone(&buzzer_cfg, 1800, 30);
    HAL_Delay(60);
    buzzer_off(&buzzer_cfg);
}

static void ps_lose_beep(void) {
    buzzer_tone(&buzzer_cfg, 700, 25);
    HAL_Delay(60);
    buzzer_off(&buzzer_cfg);
}

/* ---------- D5611 seven-segment display ---------- */
/*
 * D5611 pin map used here:
 *  segment a = pin 7, b = pin 6, c = pin 4, d = pin 2,
 *  e = pin 1, f = pin 9, g = pin 10. DP = pin 5 is unused.
 * Common pins 3 and 8 go through one 1k resistor to GND for common-cathode,
 * or through one 1k resistor to 3V3 for common-anode. Change SEVENSEG_COMMON_ANODE if needed.
 */

#define SEVENSEG_SEG_A            0x01U
#define SEVENSEG_SEG_B            0x02U
#define SEVENSEG_SEG_C            0x04U
#define SEVENSEG_SEG_D            0x08U
#define SEVENSEG_SEG_E            0x10U
#define SEVENSEG_SEG_F            0x20U
#define SEVENSEG_SEG_G            0x40U

static void ps_sevenseg_write_pin(GPIO_TypeDef* port, uint16_t pin, uint8_t on) {
#if SEVENSEG_COMMON_ANODE
    HAL_GPIO_WritePin(port, pin, on ? GPIO_PIN_RESET : GPIO_PIN_SET);
#else
    HAL_GPIO_WritePin(port, pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
#endif
}

static void ps_sevenseg_set_segments(uint8_t pattern) {
    ps_sevenseg_write_pin(SEVENSEG_A_GPIO_PORT, SEVENSEG_A_GPIO_PIN, (pattern & SEVENSEG_SEG_A) != 0U);
    ps_sevenseg_write_pin(SEVENSEG_B_GPIO_PORT, SEVENSEG_B_GPIO_PIN, (pattern & SEVENSEG_SEG_B) != 0U);
    ps_sevenseg_write_pin(SEVENSEG_C_GPIO_PORT, SEVENSEG_C_GPIO_PIN, (pattern & SEVENSEG_SEG_C) != 0U);
    ps_sevenseg_write_pin(SEVENSEG_D_GPIO_PORT, SEVENSEG_D_GPIO_PIN, (pattern & SEVENSEG_SEG_D) != 0U);
    ps_sevenseg_write_pin(SEVENSEG_E_GPIO_PORT, SEVENSEG_E_GPIO_PIN, (pattern & SEVENSEG_SEG_E) != 0U);
    ps_sevenseg_write_pin(SEVENSEG_F_GPIO_PORT, SEVENSEG_F_GPIO_PIN, (pattern & SEVENSEG_SEG_F) != 0U);
    ps_sevenseg_write_pin(SEVENSEG_G_GPIO_PORT, SEVENSEG_G_GPIO_PIN, (pattern & SEVENSEG_SEG_G) != 0U);
}

static void ps_sevenseg_show_digit(uint8_t digit) {
    static const uint8_t digit_patterns[10] = {
        SEVENSEG_SEG_A | SEVENSEG_SEG_B | SEVENSEG_SEG_C | SEVENSEG_SEG_D | SEVENSEG_SEG_E | SEVENSEG_SEG_F,                 /* 0 */
        SEVENSEG_SEG_B | SEVENSEG_SEG_C,                                                                                     /* 1 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_B | SEVENSEG_SEG_D | SEVENSEG_SEG_E | SEVENSEG_SEG_G,                                  /* 2 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_B | SEVENSEG_SEG_C | SEVENSEG_SEG_D | SEVENSEG_SEG_G,                                  /* 3 */
        SEVENSEG_SEG_B | SEVENSEG_SEG_C | SEVENSEG_SEG_F | SEVENSEG_SEG_G,                                                    /* 4 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_C | SEVENSEG_SEG_D | SEVENSEG_SEG_F | SEVENSEG_SEG_G,                                  /* 5 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_C | SEVENSEG_SEG_D | SEVENSEG_SEG_E | SEVENSEG_SEG_F | SEVENSEG_SEG_G,                 /* 6 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_B | SEVENSEG_SEG_C,                                                                    /* 7 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_B | SEVENSEG_SEG_C | SEVENSEG_SEG_D | SEVENSEG_SEG_E | SEVENSEG_SEG_F | SEVENSEG_SEG_G, /* 8 */
        SEVENSEG_SEG_A | SEVENSEG_SEG_B | SEVENSEG_SEG_C | SEVENSEG_SEG_D | SEVENSEG_SEG_F | SEVENSEG_SEG_G                  /* 9 */
    };

    if (digit > 9U) {
        ps_sevenseg_set_segments(0);
        return;
    }

    ps_sevenseg_set_segments(digit_patterns[digit]);
}

static void ps_sevenseg_blank(void) {
    ps_sevenseg_set_segments(0);
}

static void ps_init_sevenseg(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    GPIO_InitStruct.Pin = SEVENSEG_A_GPIO_PIN | SEVENSEG_F_GPIO_PIN | SEVENSEG_G_GPIO_PIN;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SEVENSEG_B_GPIO_PIN | SEVENSEG_C_GPIO_PIN |
                          SEVENSEG_D_GPIO_PIN;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = SEVENSEG_E_GPIO_PIN;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    ps_sevenseg_blank();
}

static void ps_update_sevenseg(const PixelSiegeContext* ctx, uint32_t now) {
    if (ctx->state != PS_BATTLE) {
        ps_sevenseg_blank();
        return;
    }

    if (ctx->player_dead) {
        uint32_t remain_ms = (now >= ctx->respawn_until_tick) ? 0U : (ctx->respawn_until_tick - now);
        uint8_t remain_s = (uint8_t)((remain_ms + 999U) / 1000U);
        if (remain_s > 9U) remain_s = 9U;
        ps_sevenseg_show_digit(remain_s);
        return;
    }

    ps_sevenseg_show_digit(ctx->player_level);
}

/* ---------- setup ---------- */

static void ps_clear_minion(SimpleMinion* minion) {
    minion->active = 0;
    minion->kind = 0;
    minion->x = 0;
    minion->y = 0;
    minion->hp = 0;
    minion->max_hp = 0;
    minion->atk = 0;
    minion->last_attack_tick = 0;
    minion->freeze_until_tick = 0;
    minion->slow_until_tick = 0;
    minion->hit_flash_until_tick = 0;
}

static void ps_reset_minions(PixelSiegeContext* ctx) {
    int i;
    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        ps_clear_minion(&ctx->player_minions[i]);
    }
    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        ps_clear_minion(&ctx->enemy_minions[i]);
    }
}

static void ps_reset_attack_effect(PixelSiegeContext* ctx) {
    ctx->attack_effect.active = 0;
    ctx->attack_effect.type = EFFECT_NONE;
    ctx->attack_effect.variant = 0;
    ctx->attack_effect.start_x = 0;
    ctx->attack_effect.end_x = 0;
    ctx->attack_effect.y = 0;
    ctx->attack_effect.start_tick = 0;
    ctx->attack_effect.until_tick = 0;
}

static void ps_clear_projectile(SimpleProjectile* projectile) {
    projectile->active = 0;
    projectile->x = 0;
    projectile->y = 0;
    projectile->vx = 0;
    projectile->vy = 0;
    projectile->colour = COL_ENEMY;
    projectile->damage = 1;
    projectile->target_type = 0;
    projectile->target_index = -1;
    projectile->effect = PROJ_EFFECT_NONE;
    projectile->effect_until_tick = 0;
    projectile->expire_tick = 0;
}

static void ps_reset_projectiles(PixelSiegeContext* ctx) {
    int i;
    for (i = 0; i < MAX_ENEMY_PROJECTILES; i++) {
        ps_clear_projectile(&ctx->projectiles[i]);
    }
}

static void ps_setup_player(PixelSiegeContext* ctx) {
    ctx->player.x = PLAYER_START_X;
    ctx->player.y = PLAYER_Y_POS;
    ctx->player.atk = 1;

    switch (ctx->selected_hero) {
        case HERO_ARCHER:
            ctx->player.max_hp = 8;
            break;
        case HERO_MAGE:
            ctx->player.max_hp = 7;
            break;
        case HERO_WARRIOR:
        default:
            ctx->player.max_hp = 10;
            break;
    }
    ctx->player.hp = ctx->player.max_hp;
}

static void ps_setup_objectives(PixelSiegeContext* ctx) {
    ctx->mini_boss_1.x = MINI_BOSS_1_X;
    ctx->mini_boss_1.y = MINI_BOSS_1_Y;
    ctx->mini_boss_1.max_hp = 8;
    ctx->mini_boss_1.hp = 8;
    ctx->mini_boss_1.atk = 1;
    ctx->mini_boss_1.alive = 1;
    ctx->mini_boss_1.range = MINI_BOSS_ATTACK_RANGE;
    ctx->mini_boss_1.last_attack_tick = 0;
    ctx->mini_boss_1.hit_flash_until_tick = 0;
    ctx->mini_boss_1.freeze_until_tick = 0;
    ctx->mini_boss_1.kind = BOSS_KIND_MINI_RAPID;
    ctx->mini_boss_1.phase = BOSS_PHASE_1;
    ctx->mini_boss_1.last_phase_tick = 0;
    ctx->mini_boss_1.last_special_tick = 0;

    ctx->mini_boss_2.x = MINI_BOSS_2_X;
    ctx->mini_boss_2.y = MINI_BOSS_2_Y;
    ctx->mini_boss_2.max_hp = 8;
    ctx->mini_boss_2.hp = 8;
    ctx->mini_boss_2.atk = 1;
    ctx->mini_boss_2.alive = 1;
    ctx->mini_boss_2.range = MINI_BOSS_ATTACK_RANGE;
    ctx->mini_boss_2.last_attack_tick = 0;
    ctx->mini_boss_2.hit_flash_until_tick = 0;
    ctx->mini_boss_2.freeze_until_tick = 0;
    ctx->mini_boss_2.kind = BOSS_KIND_MINI_CONTROL;
    ctx->mini_boss_2.phase = BOSS_PHASE_1;
    ctx->mini_boss_2.last_phase_tick = 0;
    ctx->mini_boss_2.last_special_tick = 0;

    ctx->tower.x = ENEMY_TOWER_X;
    ctx->tower.y = ENEMY_TOWER_Y;
    ctx->tower.max_hp = 14;
    ctx->tower.hp = 14;
    ctx->tower.alive = 1;
    ctx->tower.range = TOWER_ATTACK_RANGE;
    ctx->tower.last_attack_tick = 0;
    ctx->tower.hit_flash_until_tick = 0;

    ctx->final_boss.x = FINAL_BOSS_X;
    ctx->final_boss.y = FINAL_BOSS_Y;
    ctx->final_boss.max_hp = 14;
    ctx->final_boss.hp = 14;
    ctx->final_boss.atk = 2;
    ctx->final_boss.alive = 0;
    ctx->final_boss.range = FINAL_BOSS_ATTACK_RANGE;
    ctx->final_boss.last_attack_tick = 0;
    ctx->final_boss.hit_flash_until_tick = 0;
    ctx->final_boss.freeze_until_tick = 0;
    ctx->final_boss.kind = BOSS_KIND_FINAL;
    ctx->final_boss.phase = BOSS_PHASE_1;
    ctx->final_boss.last_phase_tick = 0;
    ctx->final_boss.last_special_tick = 0;

    ctx->crystal.x = CRYSTAL_X;
    ctx->crystal.y = CRYSTAL_Y;
    ctx->crystal.max_hp = 12;
    ctx->crystal.hp = 12;
    ctx->crystal.alive = 0;
    ctx->crystal.range = 0;
    ctx->crystal.last_attack_tick = 0;
    ctx->crystal.hit_flash_until_tick = 0;

    ctx->friend_tower.x = FRIEND_TOWER_X;
    ctx->friend_tower.y = FRIEND_TOWER_Y;
    ctx->friend_tower.max_hp = FRIEND_TOWER_MAX_HP;
    ctx->friend_tower.hp = FRIEND_TOWER_MAX_HP;
    ctx->friend_tower.alive = 1;
    ctx->friend_tower.range = 0;
    ctx->friend_tower.last_attack_tick = 0;
    ctx->friend_tower.hit_flash_until_tick = 0;

    /* The final version uses the friendly tower as the main defence target. */
    ctx->friend_crystal.x = FRIEND_CRYSTAL_X;
    ctx->friend_crystal.y = FRIEND_CRYSTAL_Y;
    ctx->friend_crystal.max_hp = FRIEND_CRYSTAL_MAX_HP;
    ctx->friend_crystal.hp = 0;
    ctx->friend_crystal.alive = 0;
    ctx->friend_crystal.range = 0;
    ctx->friend_crystal.last_attack_tick = 0;
    ctx->friend_crystal.hit_flash_until_tick = 0;
}

static void ps_setup_battle(PixelSiegeContext* ctx) {
    ps_setup_player(ctx);
    ps_setup_objectives(ctx);
    ps_reset_minions(ctx);
    ps_reset_feedback(ctx);
    ps_reset_attack_effect(ctx);

    /* Start the wave timer from the current tick.
     * Otherwise the first wave can spawn immediately because HAL_GetTick()
     * has already been running before the battle begins.
     */
    ctx->last_player_spawn_tick = HAL_GetTick();
    ctx->last_enemy_spawn_tick = HAL_GetTick();
    ctx->last_player_attack_tick = 0;
    ctx->last_player_skill_tick = 0;
    ctx->last_player_heal_tick = 0;
    ctx->player_heal_effect_until_tick = 0;
    ctx->player_skill_active_until_tick = 0;
    ctx->player_hit_flash_until_tick = 0;
    ctx->player_freeze_until_tick = 0;
    ctx->player_slow_until_tick = 0;
    ctx->last_fountain_heal_tick = 0;
    ctx->fountain_flash_until_tick = 0;
    ctx->recall_start_tick = 0;
    ctx->recall_speed_boost_until_tick = 0;
    ctx->recall_button_last_tick = 0;
    ctx->recall_active = 0;
    ctx->recall_button_was_pressed = 0;
    ctx->player_level = 1;
    ctx->player_exp = 0;
    ctx->level_flash_until_tick = 0;
    ctx->player_dead = 0;
    ctx->respawn_until_tick = 0;
    ctx->player_won = 0;
    ctx->combo_hits = 0;
    ctx->camera_x = 0;
    ctx->stage = STAGE_MINI_BOSSES;

    ps_reset_projectiles(ctx);
    ps_update_camera(ctx);
}

/* ---------- stage ---------- */

static void ps_update_stage_progress(PixelSiegeContext* ctx) {
    if (ctx->stage == STAGE_MINI_BOSSES) {
        if (!ctx->mini_boss_1.alive && !ctx->mini_boss_2.alive) {
            ctx->stage = STAGE_TOWER;
            ps_set_feedback(ctx, "TOWER OPEN", COL_GOOD, 0);
        }
        return;
    }

    if (ctx->stage == STAGE_TOWER) {
        if (!ctx->tower.alive) {
            ctx->stage = STAGE_FINAL_BOSS;
            ctx->final_boss.alive = 1;
            ctx->final_boss.hp = ctx->final_boss.max_hp;
            ctx->final_boss.phase = BOSS_PHASE_1;
            ctx->final_boss.last_attack_tick = 0;
            ctx->final_boss.last_special_tick = 0;
            ps_set_feedback(ctx, "FINAL BOSS", COL_ENEMY, 0);
        }
        return;
    }

    if (ctx->stage == STAGE_FINAL_BOSS) {
        if (!ctx->final_boss.alive) {
            ctx->stage = STAGE_CRYSTAL;
            ctx->crystal.alive = 1;
            ctx->crystal.hp = ctx->crystal.max_hp;
            ps_set_feedback(ctx, "CRYSTAL", COL_MAGE, 0);
        }
        return;
    }

    if (ctx->stage == STAGE_CRYSTAL) {
        if (!ctx->crystal.alive) {
            ctx->stage = STAGE_COMPLETE;
        }
    }
}

/* ---------- target helpers ---------- */

static int8_t ps_find_player_minion_in_range(const PixelSiegeContext* ctx, int16_t attacker_x, int16_t range) {
    int i;
    int8_t best_index = -1;
    int16_t best_dist = 10000;

    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        if (!ctx->player_minions[i].active) continue;
        {
            int16_t dist = ps_abs_i16(attacker_x - ps_minion_center_x(&ctx->player_minions[i]));
            if (dist <= range && dist < best_dist) {
                best_dist = dist;
                best_index = (int8_t)i;
            }
        }
    }
    return best_index;
}

static int8_t ps_find_enemy_minion_in_range(const PixelSiegeContext* ctx, int16_t attacker_x, int16_t range) {
    int i;
    int8_t best_index = -1;
    int16_t best_dist = 10000;

    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        if (!ctx->enemy_minions[i].active) continue;
        {
            int16_t dist = ps_abs_i16(attacker_x - ps_minion_center_x(&ctx->enemy_minions[i]));
            if (dist <= range && dist < best_dist) {
                best_dist = dist;
                best_index = (int8_t)i;
            }
        }
    }
    return best_index;
}

static AttackTarget ps_find_stage_target(const PixelSiegeContext* ctx, uint16_t range) {
    AttackTarget target;
    int16_t px = ps_player_center_x(ctx);

    target.type = TARGET_NONE;
    target.index = -1;
    target.x = px;

    if (ctx->stage == STAGE_MINI_BOSSES) {
        int16_t best_dist = 10000;

        if (ctx->mini_boss_1.alive) {
            int16_t dist = ps_abs_i16(px - ps_boss_center_x(&ctx->mini_boss_1));
            if (dist <= range && dist < best_dist) {
                best_dist = dist;
                target.type = TARGET_MINI_BOSS_1;
                target.x = ps_boss_center_x(&ctx->mini_boss_1);
            }
        }

        if (ctx->mini_boss_2.alive) {
            int16_t dist = ps_abs_i16(px - ps_boss_center_x(&ctx->mini_boss_2));
            if (dist <= range && dist < best_dist) {
                best_dist = dist;
                target.type = TARGET_MINI_BOSS_2;
                target.x = ps_boss_center_x(&ctx->mini_boss_2);
            }
        }

        return target;
    }

    if (ctx->stage == STAGE_TOWER &&
        ctx->tower.alive &&
        ps_in_circle_x(px, ps_tower_center_x(&ctx->tower), range)) {
        target.type = TARGET_TOWER;
        target.x = ps_tower_center_x(&ctx->tower);
        return target;
    }

    if (ctx->stage == STAGE_FINAL_BOSS &&
        ctx->final_boss.alive &&
        ps_in_circle_x(px, ps_boss_center_x(&ctx->final_boss), range)) {
        target.type = TARGET_FINAL_BOSS;
        target.x = ps_boss_center_x(&ctx->final_boss);
        return target;
    }

    if (ctx->stage == STAGE_CRYSTAL &&
        ctx->crystal.alive &&
        ps_in_circle_x(px, ps_tower_center_x(&ctx->crystal), range)) {
        target.type = TARGET_CRYSTAL;
        target.x = ps_tower_center_x(&ctx->crystal);
        return target;
    }

    return target;
}

static AttackTarget ps_select_target(const PixelSiegeContext* ctx, uint8_t execute_priority) {
    AttackTarget target;
    int8_t minion_index;
    int16_t px = ps_player_center_x(ctx);
    uint16_t range = execute_priority ? WARRIOR_ATTACK_RANGE : ps_player_attack_range(ctx);

    target.type = TARGET_NONE;
    target.index = -1;
    target.x = px;

    target = ps_find_stage_target(ctx, range);
    if (target.type != TARGET_NONE) {
        return target;
    }

    minion_index = ps_find_enemy_minion_in_range(ctx, px, range + 4);
    if (minion_index >= 0) {
        target.type = TARGET_ENEMY_MINION;
        target.index = minion_index;
        target.x = ps_minion_center_x(&ctx->enemy_minions[minion_index]);
        return target;
    }

    return target;
}

static uint8_t ps_boss_hp_pct(const EnemyBoss* boss) {
    if (boss->max_hp == 0) return 0;
    return (uint8_t)(((uint32_t)boss->hp * 100U) / (uint32_t)boss->max_hp);
}

static BossPhase ps_phase_from_thresholds(uint8_t hp_pct, uint8_t p2_pct, uint8_t p3_pct) {
    if (hp_pct <= p3_pct) return BOSS_PHASE_3;
    if (hp_pct <= p2_pct) return BOSS_PHASE_2;
    return BOSS_PHASE_1;
}

static void ps_update_boss_phase(EnemyBoss* boss, uint32_t now) {
    uint8_t hp_pct;
    BossPhase next_phase;

    if (!boss->alive) return;

    hp_pct = ps_boss_hp_pct(boss);

    switch (boss->kind) {
        case BOSS_KIND_MINI_RAPID:
            next_phase = ps_phase_from_thresholds(hp_pct, MINI_BOSS_1_P2_PCT, MINI_BOSS_1_P3_PCT);
            break;
        case BOSS_KIND_MINI_CONTROL:
            next_phase = ps_phase_from_thresholds(hp_pct, MINI_BOSS_2_P2_PCT, MINI_BOSS_2_P3_PCT);
            break;
        case BOSS_KIND_FINAL:
        default:
            next_phase = ps_phase_from_thresholds(hp_pct, FINAL_BOSS_P2_PCT, FINAL_BOSS_P3_PCT);
            break;
    }

    if (next_phase != boss->phase) {
        boss->phase = next_phase;
        boss->last_phase_tick = now;
    }
}

/* ---------- attack effect ---------- */

static void ps_start_attack_effect(PixelSiegeContext* ctx, AttackEffectType type, uint8_t variant, int16_t target_x) {
    ctx->attack_effect.active = 1;
    ctx->attack_effect.type = type;
    ctx->attack_effect.variant = variant;
    ctx->attack_effect.start_x = ps_player_center_x(ctx);
    ctx->attack_effect.end_x = target_x;
    ctx->attack_effect.y = ctx->player.y + 8;
    ctx->attack_effect.start_tick = HAL_GetTick();
    ctx->attack_effect.until_tick = HAL_GetTick() + ATTACK_EFFECT_MS;
}

static void ps_render_attack_effect(const PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    uint32_t elapsed;
    uint32_t duration;
    int16_t current_world_x;
    int16_t start_sx, cur_sx;
    int16_t y;

    if (!ctx->attack_effect.active || now >= ctx->attack_effect.until_tick) return;

    elapsed = now - ctx->attack_effect.start_tick;
    duration = ctx->attack_effect.until_tick - ctx->attack_effect.start_tick;
    if (duration == 0) duration = 1;

    current_world_x = ctx->attack_effect.start_x +
                      (int16_t)(((int32_t)(ctx->attack_effect.end_x - ctx->attack_effect.start_x) * (int32_t)elapsed) / (int32_t)duration);

    start_sx = ps_world_to_screen_x(ctx, ctx->attack_effect.start_x);
    cur_sx = ps_world_to_screen_x(ctx, current_world_x);
    y = ctx->attack_effect.y;

    switch (ctx->attack_effect.type) {
        case EFFECT_WARRIOR:
            if (ps_visible_world_x(ctx, ctx->attack_effect.start_x, 30)) {
                /* Normal warrior attack: keep small; big crescent is rendered separately by skill timing. */
                ps_fill_box(start_sx + 8, y - 8, 18, 5, COL_ATTACK);
                ps_fill_box(start_sx + 20, y - 12, 5, 12, COL_ATTACK);
            }
            break;

        case EFFECT_MAGE:
            if (ctx->attack_effect.variant == 1U) {
                if (ps_visible_world_x(ctx, ctx->attack_effect.start_x, MAGE_SKILL_RANGE + 16)) {
                    int16_t r = MAGE_SKILL_RANGE;
                    ps_fill_box(start_sx - r, ctx->player.y + 4, 18, 6, COL_ICE);
                    ps_fill_box(start_sx + r - 18, ctx->player.y + 4, 18, 6, COL_ICE);
                    ps_fill_box(start_sx - 4, ctx->player.y + 8 - r, 8, 18, COL_ICE_LIGHT);
                    ps_fill_box(start_sx - 4, ctx->player.y + 8 + r - 18, 8, 18, COL_ICE_LIGHT);
                    LCD_Draw_Circle(start_sx, ctx->player.y + 8, (uint16_t)(r / 2), COL_ICE_SHADE, 0);
                    LCD_Draw_Circle(start_sx, ctx->player.y + 8, (uint16_t)r, COL_ICE, 0);
                }
            } else {
                if (ps_visible_world_x(ctx, current_world_x, 18)) {
                    ps_fill_box(cur_sx - 6, y - 6, 12, 12, COL_MAGE);
                    ps_fill_box(cur_sx - 10, y - 3, 20, 6, COL_ICE_LIGHT);
                    ps_fill_box(cur_sx - 3, y - 10, 6, 20, COL_ICE);
                }
            }
            break;

        case EFFECT_ARCHER:
            if (ps_visible_world_x(ctx, ctx->attack_effect.start_x, 12) ||
                ps_visible_world_x(ctx, current_world_x, 12)) {
                ps_fill_box(cur_sx - 8, y - 3, 16, 5, COL_ORANGE);
                ps_fill_box(cur_sx + 4, y - 5, 5, 10, COL_ORANGE);
                if (ctx->attack_effect.variant == 2U) {
                    ps_fill_box(cur_sx - 9, y - 8, 16, 5, COL_ATTACK);
                    ps_fill_box(cur_sx + 3, y - 10, 5, 10, COL_ATTACK);
                }
            }
            break;

        case EFFECT_NONE:
        default:
            break;
    }
}


/* ---------- projectile ---------- */

static SimpleProjectile* ps_alloc_projectile(PixelSiegeContext* ctx) {
    int i;
    for (i = 0; i < MAX_ENEMY_PROJECTILES; i++) {
        if (!ctx->projectiles[i].active) {
            return &ctx->projectiles[i];
        }
    }
    return NULL;
}

static void ps_spawn_projectile_ex(PixelSiegeContext* ctx,
                                   int16_t from_x, int16_t from_y,
                                   int8_t vx, int8_t vy,
                                   uint8_t colour, uint8_t damage,
                                   uint8_t target_type, int8_t target_index,
                                   ProjectileEffect effect, uint32_t effect_until_tick,
                                   uint32_t now) {
    SimpleProjectile* projectile = ps_alloc_projectile(ctx);
    if (projectile == NULL) return;

    projectile->active = 1;
    projectile->x = from_x;
    projectile->y = from_y;
    projectile->vx = vx;
    projectile->vy = vy;
    projectile->colour = colour;
    projectile->damage = damage;
    projectile->target_type = target_type;
    projectile->target_index = target_index;
    projectile->effect = effect;
    projectile->effect_until_tick = effect_until_tick;
    projectile->expire_tick = now + PROJECTILE_TTL_MS;
}

static void ps_spawn_projectile(PixelSiegeContext* ctx,
                                int16_t from_x, int16_t from_y,
                                uint8_t colour, uint8_t damage,
                                uint8_t target_type, int8_t target_index,
                                uint32_t now) {
    ps_spawn_projectile_ex(ctx, from_x, from_y, -ENEMY_SHOT_SPEED, 0,
                           colour, damage, target_type, target_index,
                           PROJ_EFFECT_NONE, 0, now);
}

static void ps_damage_player_minion(SimpleMinion* target, uint8_t damage) {
    if (target->hp > damage) {
        target->hp -= damage;
        target->hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
    } else {
        ps_clear_minion(target);
    }
}

static uint8_t ps_boss_can_attack(const EnemyBoss* boss, uint32_t now) {
    return boss->alive && now >= boss->freeze_until_tick;
}

static uint8_t ps_minion_can_move(const SimpleMinion* minion, uint32_t now) {
    if (now < minion->freeze_until_tick) return 0;
    if (now < minion->slow_until_tick) return ((now / 150U) % 2U) == 0U;
    return 1;
}

static uint32_t ps_mini_boss_1_cd(const EnemyBoss* boss) {
    switch (boss->phase) {
        case BOSS_PHASE_2: return MINI_BOSS_1_CD_P2;
        case BOSS_PHASE_3: return MINI_BOSS_1_CD_P3;
        case BOSS_PHASE_1:
        default: return MINI_BOSS_1_CD_P1;
    }
}

static uint32_t ps_mini_boss_2_cd(const EnemyBoss* boss) {
    switch (boss->phase) {
        case BOSS_PHASE_2: return MINI_BOSS_2_CD_P2;
        case BOSS_PHASE_3: return MINI_BOSS_2_CD_P3;
        case BOSS_PHASE_1:
        default: return MINI_BOSS_2_CD_P1;
    }
}

static uint32_t ps_final_boss_cd(const EnemyBoss* boss) {
    switch (boss->phase) {
        case BOSS_PHASE_2: return FINAL_BOSS_CD_P2;
        case BOSS_PHASE_3: return FINAL_BOSS_CD_P3;
        case BOSS_PHASE_1:
        default: return FINAL_BOSS_CD_P1;
    }
}

static void ps_try_spawn_from_towerlike(PixelSiegeContext* ctx, EnemyTowerLike* tower, uint32_t now, uint32_t interval) {
    int8_t target_minion;

    if (!tower->alive) return;
    if ((now - tower->last_attack_tick) < interval) return;

    target_minion = ps_find_player_minion_in_range(ctx, ps_tower_center_x(tower), tower->range);
    if (target_minion >= 0) {
        tower->last_attack_tick = now;
        ps_spawn_projectile(ctx, tower->x, tower->y + 10, COL_TOWER, 1, 1, target_minion, now);
        return;
    }

    if (!ctx->player_dead &&
        ps_in_circle_x(ps_player_center_x(ctx), ps_tower_center_x(tower), tower->range)) {
        tower->last_attack_tick = now;
        ps_spawn_projectile(ctx, tower->x, tower->y + 10, COL_TOWER, 1, 0, -1, now);
    }
}

static void ps_try_spawn_mini_boss_1(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now) {
    int8_t target_minion;
    uint32_t cd;

    if (!ps_boss_can_attack(boss, now)) return;

    ps_update_boss_phase(boss, now);
    cd = ps_mini_boss_1_cd(boss);
    if ((now - boss->last_attack_tick) < cd) return;

    target_minion = ps_find_player_minion_in_range(ctx, ps_boss_center_x(boss), boss->range);

    boss->last_attack_tick = now;

    if (target_minion >= 0) {
        ps_spawn_projectile(ctx, boss->x, boss->y + 8, COL_ORANGE, 1, 1, target_minion, now);
        if (boss->phase >= BOSS_PHASE_2) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 5, -ENEMY_SHOT_SPEED, 0,
                                   COL_ATTACK, 1, 1, target_minion,
                                   PROJ_EFFECT_NONE, 0, now);
        }
        return;
    }

    if (!ctx->player_dead &&
        ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(boss), boss->range)) {
        ps_spawn_projectile(ctx, boss->x, boss->y + 8, COL_ORANGE, 1, 0, -1, now);
        if (boss->phase >= BOSS_PHASE_2) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 5, -ENEMY_SHOT_SPEED, 0,
                                   COL_ATTACK, 1, 0, -1,
                                   PROJ_EFFECT_NONE, 0, now);
        }
        if (boss->phase == BOSS_PHASE_3) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 11, -(ENEMY_SHOT_SPEED + 1), 0,
                                   COL_ATTACK, 2, 0, -1,
                                   PROJ_EFFECT_NONE, 0, now);
        }
    }
}

static void ps_try_spawn_mini_boss_2(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now) {
    int8_t target_minion;
    uint32_t cd;
    ProjectileEffect effect = PROJ_EFFECT_MINION_SLOW;
    uint32_t effect_until_tick = now + MAGE_FREEZE_MS + MAGE_SLOW_MS;

    if (!ps_boss_can_attack(boss, now)) return;

    ps_update_boss_phase(boss, now);
    cd = ps_mini_boss_2_cd(boss);
    if ((now - boss->last_attack_tick) < cd) return;

    if (boss->phase == BOSS_PHASE_3) {
        effect = PROJ_EFFECT_MINION_FREEZE;
        effect_until_tick = now + MAGE_FREEZE_MS;
    }

    target_minion = ps_find_player_minion_in_range(ctx, ps_boss_center_x(boss), boss->range);
    boss->last_attack_tick = now;

    if (target_minion >= 0) {
        ps_spawn_projectile_ex(ctx, boss->x, boss->y + 8, -ENEMY_SHOT_SPEED, 0,
                               COL_MAGE, 1, 1, target_minion,
                               effect, effect_until_tick, now);
        return;
    }

    if (!ctx->player_dead &&
        ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(boss), boss->range)) {
        ProjectileEffect player_effect = (boss->phase == BOSS_PHASE_3)
                                         ? PROJ_EFFECT_PLAYER_FREEZE
                                         : PROJ_EFFECT_PLAYER_SLOW;
        uint32_t player_until = (boss->phase == BOSS_PHASE_3)
                                ? (now + PLAYER_FREEZE_MS)
                                : (now + PLAYER_SLOW_MS);

        ps_spawn_projectile_ex(ctx, boss->x, boss->y + 8, -ENEMY_SHOT_SPEED, 0,
                               COL_MAGE, 1, 0, -1,
                               player_effect, player_until, now);

        if (boss->phase >= BOSS_PHASE_2) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 3, -ENEMY_SHOT_SPEED, 0,
                                   COL_MAGE, 1, 0, -1,
                                   PROJ_EFFECT_PLAYER_SLOW, now + PLAYER_SLOW_MS, now);
        }
    }
}

static void ps_apply_final_boss_aoe(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now) {
    int i;

    if (boss->phase != BOSS_PHASE_3) return;
    if ((now - boss->last_special_tick) < FINAL_BOSS_AOE_INTERVAL) return;

    boss->last_special_tick = now;

    if (ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(boss), FINAL_BOSS_AOE_RANGE)) {
        if (ctx->player.hp > FINAL_BOSS_AOE_DAMAGE) ctx->player.hp -= FINAL_BOSS_AOE_DAMAGE;
        else ctx->player.hp = 0;
        ctx->player_hit_flash_until_tick = now + PLAYER_HIT_FLASH_MS;
        ps_set_feedback(ctx, "BLAST", COL_ENEMY, FINAL_BOSS_AOE_DAMAGE);
    }

    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        if (!ctx->player_minions[i].active) continue;
        if (ps_in_circle_x(ps_minion_center_x(&ctx->player_minions[i]), ps_boss_center_x(boss), FINAL_BOSS_AOE_RANGE)) {
            ps_damage_player_minion(&ctx->player_minions[i], 2);
        }
    }
}

static void ps_try_spawn_final_boss(PixelSiegeContext* ctx, EnemyBoss* boss, uint32_t now) {
    int8_t target_minion;
    uint32_t cd;

    if (!ps_boss_can_attack(boss, now)) return;

    ps_update_boss_phase(boss, now);
    ps_apply_final_boss_aoe(ctx, boss, now);

    cd = ps_final_boss_cd(boss);
    if ((now - boss->last_attack_tick) < cd) return;

    target_minion = ps_find_player_minion_in_range(ctx, ps_boss_center_x(boss), boss->range);
    boss->last_attack_tick = now;

    if (target_minion >= 0) {
        ps_spawn_projectile(ctx, boss->x, boss->y + 10, COL_DARK_RED, 2, 1, target_minion, now);

        if (boss->phase >= BOSS_PHASE_2) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 5, -(ENEMY_SHOT_SPEED + 1), 0,
                                   COL_ATTACK, 1, 1, target_minion,
                                   PROJ_EFFECT_NONE, 0, now);
        }

        if (boss->phase == BOSS_PHASE_3) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 15, -(ENEMY_SHOT_SPEED + 1), 0,
                                   COL_ATTACK, 1, 1, target_minion,
                                   PROJ_EFFECT_NONE, 0, now);
        }
        return;
    }

    if (!ctx->player_dead &&
        ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(boss), boss->range)) {
        ps_spawn_projectile(ctx, boss->x, boss->y + 10, COL_DARK_RED, 2, 0, -1, now);

        if (boss->phase >= BOSS_PHASE_2) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 5, -(ENEMY_SHOT_SPEED + 1), 0,
                                   COL_ATTACK, 1, 0, -1,
                                   PROJ_EFFECT_NONE, 0, now);
        }

        if (boss->phase == BOSS_PHASE_3) {
            ps_spawn_projectile_ex(ctx, boss->x, boss->y + 15, -(ENEMY_SHOT_SPEED + 1), 0,
                                   COL_ATTACK, 1, 0, -1,
                                   PROJ_EFFECT_NONE, 0, now);
        }
    }
}

static void ps_try_spawn_enemy_projectile(PixelSiegeContext* ctx, uint32_t now) {
    if (ctx->stage == STAGE_MINI_BOSSES) {
        ps_try_spawn_mini_boss_1(ctx, &ctx->mini_boss_1, now);
        ps_try_spawn_mini_boss_2(ctx, &ctx->mini_boss_2, now);
        return;
    }

    if (ctx->stage == STAGE_TOWER) {
        ps_try_spawn_from_towerlike(ctx, &ctx->tower, now, TOWER_SHOT_INTERVAL);
        return;
    }

    if (ctx->stage == STAGE_FINAL_BOSS) {
        ps_try_spawn_final_boss(ctx, &ctx->final_boss, now);
    }
}

static void ps_apply_projectile_effect_to_player(PixelSiegeContext* ctx, const SimpleProjectile* projectile, uint32_t now) {
    switch (projectile->effect) {
        case PROJ_EFFECT_PLAYER_SLOW:
            ctx->player_slow_until_tick = projectile->effect_until_tick;
            break;
        case PROJ_EFFECT_PLAYER_FREEZE:
            ctx->player_freeze_until_tick = projectile->effect_until_tick;
            break;
        default:
            break;
    }
    ctx->player_hit_flash_until_tick = now + PLAYER_HIT_FLASH_MS;
}

static void ps_apply_projectile_effect_to_minion(SimpleMinion* minion, const SimpleProjectile* projectile) {
    switch (projectile->effect) {
        case PROJ_EFFECT_MINION_SLOW:
            minion->slow_until_tick = projectile->effect_until_tick;
            break;
        case PROJ_EFFECT_MINION_FREEZE:
            minion->freeze_until_tick = projectile->effect_until_tick;
            break;
        default:
            break;
    }
}

static void ps_update_projectiles(PixelSiegeContext* ctx, uint32_t now) {
    int i;

    for (i = 0; i < MAX_ENEMY_PROJECTILES; i++) {
        SimpleProjectile* projectile = &ctx->projectiles[i];
        int16_t target_x;

        if (!projectile->active) continue;

        if (now >= projectile->expire_tick) {
            ps_clear_projectile(projectile);
            continue;
        }

        projectile->x += projectile->vx;
        projectile->y += projectile->vy;

        if (projectile->target_type == 1) {
            if (projectile->target_index < 0 ||
                projectile->target_index >= MAX_PLAYER_MINIONS ||
                !ctx->player_minions[projectile->target_index].active) {
                ps_clear_projectile(projectile);
                continue;
            }
            target_x = ps_minion_center_x(&ctx->player_minions[projectile->target_index]);
        } else {
            if (ctx->player_dead) {
                ps_clear_projectile(projectile);
                continue;
            }
            target_x = ps_player_center_x(ctx);
        }

        if (projectile->x > target_x) continue;

        if (projectile->target_type == 1) {
            SimpleMinion* minion = &ctx->player_minions[projectile->target_index];
            ps_apply_projectile_effect_to_minion(minion, projectile);
            ps_damage_player_minion(minion, projectile->damage);
        } else {
            uint8_t damage = projectile->damage;
            if (ctx->player.hp > damage) {
                ctx->player.hp -= damage;
            } else {
                damage = ctx->player.hp;
                ctx->player.hp = 0;
            }
            ps_apply_projectile_effect_to_player(ctx, projectile, now);
            ps_set_feedback(ctx, "OUCH", COL_ENEMY, damage);
            ps_back_beep();
        }

        ps_clear_projectile(projectile);
    }
}

/* ---------- minions ---------- */

static int8_t ps_find_free_player_minion_slot(const PixelSiegeContext* ctx) {
    int i;
    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        if (!ctx->player_minions[i].active) return (int8_t)i;
    }
    return -1;
}

static int8_t ps_find_free_enemy_minion_slot(const PixelSiegeContext* ctx) {
    int i;
    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        if (!ctx->enemy_minions[i].active) return (int8_t)i;
    }
    return -1;
}

static void ps_spawn_one_player_minion(PixelSiegeContext* ctx, uint8_t kind, int16_t x, int16_t y, uint32_t now) {
    int8_t idx = ps_find_free_player_minion_slot(ctx);
    if (idx < 0) return;

    ctx->player_minions[idx].active = 1;
    ctx->player_minions[idx].kind = kind;
    ctx->player_minions[idx].x = x;
    ctx->player_minions[idx].y = y;
    ctx->player_minions[idx].hp = kind ? 3 : 2;
    ctx->player_minions[idx].max_hp = ctx->player_minions[idx].hp;
    ctx->player_minions[idx].atk = 1;
    ctx->player_minions[idx].last_attack_tick = now;
    ctx->player_minions[idx].freeze_until_tick = 0;
    ctx->player_minions[idx].slow_until_tick = 0;
    ctx->player_minions[idx].hit_flash_until_tick = 0;
}

static void ps_spawn_one_enemy_minion(PixelSiegeContext* ctx, uint8_t kind, int16_t x, int16_t y, uint32_t now) {
    int8_t idx = ps_find_free_enemy_minion_slot(ctx);
    if (idx < 0) return;

    ctx->enemy_minions[idx].active = 1;
    ctx->enemy_minions[idx].kind = kind;
    ctx->enemy_minions[idx].x = x;
    ctx->enemy_minions[idx].y = y;
    ctx->enemy_minions[idx].hp = kind ? 5 : 4;
    ctx->enemy_minions[idx].max_hp = ctx->enemy_minions[idx].hp;
    ctx->enemy_minions[idx].atk = 1;
    ctx->enemy_minions[idx].last_attack_tick = now;
    ctx->enemy_minions[idx].freeze_until_tick = 0;
    ctx->enemy_minions[idx].slow_until_tick = 0;
    ctx->enemy_minions[idx].hit_flash_until_tick = 0;
}

static int16_t ps_player_wave_spawn_x(const PixelSiegeContext* ctx) {
    if (ctx->stage == STAGE_FINAL_BOSS || ctx->stage == STAGE_CRYSTAL || ctx->stage == STAGE_COMPLETE) {
        return ENEMY_TOWER_X - 78;
    }
    if (ctx->stage == STAGE_TOWER) {
        return PLAYER_MINION_SPAWN_X + 32;
    }
    return PLAYER_MINION_SPAWN_X;
}

static int16_t ps_enemy_wave_spawn_x(const PixelSiegeContext* ctx) {
    if (ctx->stage == STAGE_FINAL_BOSS || ctx->stage == STAGE_CRYSTAL || ctx->stage == STAGE_COMPLETE) {
        return FINAL_BOSS_X - 24;
    }
    return ENEMY_MINION_SPAWN_X;
}

static void ps_spawn_player_wave(PixelSiegeContext* ctx, uint32_t now) {
    int16_t sx = ps_player_wave_spawn_x(ctx);
    ps_spawn_one_player_minion(ctx, 1, sx + 8, MINION_Y_POS, now);
    ps_spawn_one_player_minion(ctx, 0, sx, MINION_Y_POS - 10, now);
    ps_spawn_one_player_minion(ctx, 0, sx, MINION_Y_POS + 10, now);
}

static void ps_spawn_enemy_wave(PixelSiegeContext* ctx, uint32_t now) {
    int16_t sx = ps_enemy_wave_spawn_x(ctx);
    ps_spawn_one_enemy_minion(ctx, 1, sx - 8, MINION_Y_POS, now);
    ps_spawn_one_enemy_minion(ctx, 0, sx, MINION_Y_POS - 10, now);
    ps_spawn_one_enemy_minion(ctx, 0, sx, MINION_Y_POS + 10, now);
}

static void ps_try_spawn_minions(PixelSiegeContext* ctx, uint32_t now) {
    if ((now - ctx->last_player_spawn_tick) >= MINION_SPAWN_INTERVAL) {
        ctx->last_player_spawn_tick = now;
        ps_spawn_player_wave(ctx, now);
    }

    if ((now - ctx->last_enemy_spawn_tick) >= MINION_SPAWN_INTERVAL) {
        ctx->last_enemy_spawn_tick = now;
        ps_spawn_enemy_wave(ctx, now);
    }
}

static void ps_add_exp(PixelSiegeContext* ctx, uint8_t amount) {
    uint8_t old_level = ctx->player_level;

    if (ctx->player_level >= PLAYER_MAX_LEVEL) {
        return;
    }

    ctx->player_exp += amount;

    if (ctx->player_exp >= EXP_LEVEL_4) {
        ctx->player_level = 4;
    } else if (ctx->player_exp >= EXP_LEVEL_3) {
        ctx->player_level = 3;
    } else if (ctx->player_exp >= EXP_LEVEL_2) {
        ctx->player_level = 2;
    }

    if (ctx->player_level > old_level) {
        ctx->level_flash_until_tick = HAL_GetTick() + LEVEL_FLASH_MS;
        ps_set_feedback(ctx, "LEVEL UP", COL_GOOD, 0);
        ps_skill_beep();
    }
}

static uint8_t ps_exp_for_minion(const SimpleMinion* minion) {
    return minion->kind ? EXP_MINION_HEAVY : EXP_MINION_NORMAL;
}

static void ps_damage_enemy_minion(PixelSiegeContext* ctx, SimpleMinion* target, uint8_t damage) {
    if (target->hp > damage) {
        target->hp -= damage;
        target->hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
    } else {
        ps_add_exp(ctx, ps_exp_for_minion(target));
        ps_clear_minion(target);
    }
}

static void ps_damage_active_objective_from_minion(PixelSiegeContext* ctx, uint8_t damage, int16_t attacker_x) {
    if (ctx->stage == STAGE_MINI_BOSSES) {
        if (ctx->mini_boss_1.alive &&
            ps_in_circle_x(attacker_x, ps_boss_center_x(&ctx->mini_boss_1), MINION_ATTACK_RANGE)) {
            ctx->mini_boss_1.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->mini_boss_1.hp > damage) {
                ctx->mini_boss_1.hp -= damage;
            } else {
                ctx->mini_boss_1.hp = 0;
                ctx->mini_boss_1.alive = 0;
                ps_add_exp(ctx, EXP_MINI_BOSS);
            }
            return;
        }

        if (ctx->mini_boss_2.alive &&
            ps_in_circle_x(attacker_x, ps_boss_center_x(&ctx->mini_boss_2), MINION_ATTACK_RANGE)) {
            ctx->mini_boss_2.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->mini_boss_2.hp > damage) {
                ctx->mini_boss_2.hp -= damage;
            } else {
                ctx->mini_boss_2.hp = 0;
                ctx->mini_boss_2.alive = 0;
                ps_add_exp(ctx, EXP_MINI_BOSS);
            }
        }
        return;
    }

    if (ctx->stage == STAGE_TOWER &&
        ctx->tower.alive &&
        ps_in_circle_x(attacker_x, ps_tower_center_x(&ctx->tower), MINION_ATTACK_RANGE)) {
        ctx->tower.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
        if (ctx->tower.hp > damage) ctx->tower.hp -= damage;
        else { ctx->tower.hp = 0; ctx->tower.alive = 0; }
        return;
    }

    if (ctx->stage == STAGE_FINAL_BOSS &&
        ctx->final_boss.alive &&
        ps_in_circle_x(attacker_x, ps_boss_center_x(&ctx->final_boss), MINION_ATTACK_RANGE)) {
        ctx->final_boss.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
        if (ctx->final_boss.hp > damage) {
            ctx->final_boss.hp -= damage;
        } else {
            ctx->final_boss.hp = 0;
            ctx->final_boss.alive = 0;
            ps_add_exp(ctx, EXP_FINAL_BOSS);
        }
        return;
    }

    if (ctx->stage == STAGE_CRYSTAL &&
        ctx->crystal.alive &&
        ps_in_circle_x(attacker_x, ps_tower_center_x(&ctx->crystal), MINION_ATTACK_RANGE)) {
        ctx->crystal.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
        if (ctx->crystal.hp > damage) ctx->crystal.hp -= damage;
        else { ctx->crystal.hp = 0; ctx->crystal.alive = 0; }
    }
}

static void ps_update_player_minions(PixelSiegeContext* ctx, uint32_t now) {
    int i;

    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        SimpleMinion* minion = &ctx->player_minions[i];
        int16_t cx;
        int8_t target_idx;

        if (!minion->active) continue;
        cx = ps_minion_center_x(minion);
        target_idx = ps_find_enemy_minion_in_range(ctx, cx, MINION_ATTACK_RANGE);

        if (target_idx >= 0) {
            if ((now - minion->last_attack_tick) >= MINION_ATTACK_INTERVAL) {
                minion->last_attack_tick = now;
                ps_damage_enemy_minion(ctx, &ctx->enemy_minions[target_idx], minion->atk);
            }
            continue;
        }

        if ((now - minion->last_attack_tick) >= MINION_ATTACK_INTERVAL) {
            minion->last_attack_tick = now;
            ps_damage_active_objective_from_minion(ctx, minion->atk, cx);
        }

        if (ps_minion_can_move(minion, now) && minion->x < WORLD_WIDTH - 40) {
            minion->x += MINION_MOVE_SPEED;
        }
    }
}

static uint8_t ps_damage_friendly_objective_from_minion(PixelSiegeContext* ctx, uint8_t damage, int16_t attacker_x) {
    EnemyTowerLike* target = NULL;

    if (ctx->friend_tower.alive &&
        ps_in_circle_x(attacker_x, ps_tower_center_x(&ctx->friend_tower), MINION_ATTACK_RANGE + 4)) {
        target = &ctx->friend_tower;
    }

    if (target == NULL) return 0;

    target->hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
    if (target->hp > damage) {
        target->hp -= damage;
    } else {
        target->hp = 0;
        target->alive = 0;
    }

    return 1;
}

static void ps_update_enemy_minions(PixelSiegeContext* ctx, uint32_t now) {
    int i;

    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        SimpleMinion* minion = &ctx->enemy_minions[i];
        int16_t cx;
        int8_t target_idx;

        if (!minion->active) continue;
        cx = ps_minion_center_x(minion);
        target_idx = ps_find_player_minion_in_range(ctx, cx, MINION_ATTACK_RANGE);

        if (target_idx >= 0) {
            if ((now - minion->last_attack_tick) >= MINION_ATTACK_INTERVAL) {
                minion->last_attack_tick = now;
                ps_damage_player_minion(&ctx->player_minions[target_idx], minion->atk);
            }
            continue;
        }

        if (!ctx->player_dead &&
            ps_in_circle_x(cx, ps_player_center_x(ctx), MINION_ATTACK_RANGE)) {
            if ((now - minion->last_attack_tick) >= MINION_ATTACK_INTERVAL) {
                minion->last_attack_tick = now;
                if (ctx->player.hp > minion->atk) ctx->player.hp -= minion->atk;
                else ctx->player.hp = 0;
                ctx->player_hit_flash_until_tick = now + PLAYER_HIT_FLASH_MS;
                ps_set_feedback(ctx, "HIT", COL_ENEMY, minion->atk);
            }
            continue;
        }

        if ((now - minion->last_attack_tick) >= MINION_ATTACK_INTERVAL) {
            if (ps_damage_friendly_objective_from_minion(ctx, minion->atk, cx)) {
                minion->last_attack_tick = now;
                continue;
            }
        }

        if (ps_minion_can_move(minion, now) && minion->x > FRIEND_TOWER_X - 6) {
            minion->x -= MINION_MOVE_SPEED;
        }
    }
}

/* ---------- fountain ---------- */

static void ps_update_fountain(PixelSiegeContext* ctx, uint32_t now) {
    if (ctx->player_dead) return;
    if (!ps_in_circle_x(ps_player_center_x(ctx), FOUNTAIN_X, FOUNTAIN_RANGE)) return;
    if (ctx->player.hp >= ctx->player.max_hp) return;
    if ((now - ctx->last_fountain_heal_tick) < FOUNTAIN_HEAL_INTERVAL) return;

    ctx->last_fountain_heal_tick = now;
    ctx->fountain_flash_until_tick = now + FOUNTAIN_FLASH_MS;
    ctx->player.hp += 1;
    if (ctx->player.hp > ctx->player.max_hp) ctx->player.hp = ctx->player.max_hp;
}

/* ---------- combat ---------- */

static uint8_t ps_apply_damage_to_target(PixelSiegeContext* ctx, AttackTarget target, uint8_t damage) {
    switch (target.type) {
        case TARGET_ENEMY_MINION:
            if (target.index < 0 || target.index >= MAX_ENEMY_MINIONS || !ctx->enemy_minions[target.index].active) return 0;
            ctx->enemy_minions[target.index].hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->enemy_minions[target.index].hp > damage) {
                ctx->enemy_minions[target.index].hp -= damage;
            } else {
                damage = ctx->enemy_minions[target.index].hp;
                ps_add_exp(ctx, ps_exp_for_minion(&ctx->enemy_minions[target.index]));
                ps_clear_minion(&ctx->enemy_minions[target.index]);
            }
            return damage;

        case TARGET_MINI_BOSS_1:
            if (!ctx->mini_boss_1.alive) return 0;
            ctx->mini_boss_1.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->mini_boss_1.hp > damage) {
                ctx->mini_boss_1.hp -= damage;
            } else {
                damage = ctx->mini_boss_1.hp;
                ctx->mini_boss_1.hp = 0;
                ctx->mini_boss_1.alive = 0;
                ps_add_exp(ctx, EXP_MINI_BOSS);
            }
            return damage;

        case TARGET_MINI_BOSS_2:
            if (!ctx->mini_boss_2.alive) return 0;
            ctx->mini_boss_2.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->mini_boss_2.hp > damage) {
                ctx->mini_boss_2.hp -= damage;
            } else {
                damage = ctx->mini_boss_2.hp;
                ctx->mini_boss_2.hp = 0;
                ctx->mini_boss_2.alive = 0;
                ps_add_exp(ctx, EXP_MINI_BOSS);
            }
            return damage;

        case TARGET_TOWER:
            if (!ctx->tower.alive) return 0;
            ctx->tower.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->tower.hp > damage) ctx->tower.hp -= damage;
            else {
                damage = ctx->tower.hp;
                ctx->tower.hp = 0;
                ctx->tower.alive = 0;
            }
            return damage;

        case TARGET_FINAL_BOSS:
            if (!ctx->final_boss.alive) return 0;
            ctx->final_boss.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->final_boss.hp > damage) {
                ctx->final_boss.hp -= damage;
            } else {
                damage = ctx->final_boss.hp;
                ctx->final_boss.hp = 0;
                ctx->final_boss.alive = 0;
                ps_add_exp(ctx, EXP_FINAL_BOSS);
            }
            return damage;

        case TARGET_CRYSTAL:
            if (!ctx->crystal.alive) return 0;
            ctx->crystal.hit_flash_until_tick = HAL_GetTick() + TARGET_HIT_FLASH_MS;
            if (ctx->crystal.hp > damage) ctx->crystal.hp -= damage;
            else {
                damage = ctx->crystal.hp;
                ctx->crystal.hp = 0;
                ctx->crystal.alive = 0;
            }
            return damage;

        case TARGET_NONE:
        default:
            return 0;
    }
}

static void ps_apply_attack_feedback(PixelSiegeContext* ctx, uint8_t crit, uint8_t damage) {
    ps_hit_beep();
    if (crit) ps_set_feedback(ctx, "CRIT", COL_ATTACK, damage);
    else ps_set_feedback(ctx, "HIT", COL_GOOD, damage);
}

static void ps_do_basic_attack(PixelSiegeContext* ctx, AttackTarget target) {
    uint8_t hits = 1;
    uint8_t total_damage = 0;
    uint8_t crit = 0;
    uint8_t i;
    uint8_t level_bonus = ps_player_damage_bonus(ctx);
    AttackEffectType effect_type = ps_attack_effect_for_hero(ctx);

    if (target.type == TARGET_NONE) {
        ctx->combo_hits = 0;
        ps_set_feedback(ctx, "MISS", COL_ENEMY, 0);
        return;
    }

    if (ctx->selected_hero == HERO_ARCHER &&
        HAL_GetTick() < ctx->player_skill_active_until_tick) {
        hits = 2;
    }

    ctx->combo_hits++;
    if (ctx->combo_hits >= 3) {
        crit = 1;
        ctx->combo_hits = 0;
    }

    for (i = 0; i < hits; i++) {
        uint8_t dmg;

        if (ctx->player_level <= 1) {
            dmg = 1;
        } else {
            dmg = ps_random_damage((uint8_t)(1 + level_bonus), 1);
        }

        if (crit) dmg += 1;
        total_damage += ps_apply_damage_to_target(ctx, target, dmg);
    }

    ps_apply_attack_feedback(ctx, crit, total_damage);
    ps_start_attack_effect(ctx, effect_type,
                           (ctx->selected_hero == HERO_ARCHER && hits == 2) ? 2 : 0,
                           target.x);
}

static void ps_do_execute(PixelSiegeContext* ctx, AttackTarget target) {
    uint8_t hp = 0, max_hp = 1, damage, should_kill = 0, lost_hp;

    if (target.type == TARGET_NONE) {
        ps_set_feedback(ctx, "NO TARGET", COL_ENEMY, 0);
        return;
    }

    switch (target.type) {
        case TARGET_MINI_BOSS_1:  hp = ctx->mini_boss_1.hp;  max_hp = ctx->mini_boss_1.max_hp; break;
        case TARGET_MINI_BOSS_2:  hp = ctx->mini_boss_2.hp;  max_hp = ctx->mini_boss_2.max_hp; break;
        case TARGET_FINAL_BOSS:   hp = ctx->final_boss.hp;   max_hp = ctx->final_boss.max_hp;  break;
        case TARGET_ENEMY_MINION: hp = ctx->enemy_minions[target.index].hp; max_hp = ctx->enemy_minions[target.index].max_hp; break;
        case TARGET_TOWER:        hp = ctx->tower.hp;        max_hp = ctx->tower.max_hp;       break;
        case TARGET_CRYSTAL:      hp = ctx->crystal.hp;      max_hp = ctx->crystal.max_hp;     break;
        default: return;
    }

    if ((uint32_t)hp * 100U <= (uint32_t)max_hp * EXECUTE_THRESHOLD_PCT) {
        damage = hp;
        should_kill = 1;
    } else {
        lost_hp = max_hp - hp;
        damage = (uint8_t)(2U + ps_player_damage_bonus(ctx) + (uint8_t)(((uint32_t)lost_hp * EXECUTE_PERCENT + 99U) / 100U));
        if (damage > hp) damage = hp;
    }

    damage = ps_apply_damage_to_target(ctx, target, damage);
    ctx->last_player_skill_tick = HAL_GetTick();
    ps_skill_beep();
    ps_set_feedback(ctx, should_kill ? "EXEC" : "SLASH", COL_ATTACK, damage);
    ps_start_attack_effect(ctx, EFFECT_WARRIOR, 0, target.x);
}

static void ps_do_archer_skill(PixelSiegeContext* ctx, uint32_t now) {
    ctx->last_player_skill_tick = now;
    ctx->player_skill_active_until_tick = now + ARCHER_SKILL_MS;
    ps_skill_beep();
    ps_set_feedback(ctx, "RAPID", COL_PLAYER, 0);
}

static void ps_do_mage_skill(PixelSiegeContext* ctx, uint32_t now) {
    uint8_t affected = 0;
    int i;

    if (ctx->stage == STAGE_MINI_BOSSES) {
        if (ctx->mini_boss_1.alive &&
            ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(&ctx->mini_boss_1), MAGE_SKILL_RANGE)) {
            ctx->mini_boss_1.freeze_until_tick = now + MAGE_FREEZE_MS + MAGE_SLOW_MS;
            affected = 1;
        }
        if (ctx->mini_boss_2.alive &&
            ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(&ctx->mini_boss_2), MAGE_SKILL_RANGE)) {
            ctx->mini_boss_2.freeze_until_tick = now + MAGE_FREEZE_MS + MAGE_SLOW_MS;
            affected = 1;
        }
    }

    if (ctx->stage == STAGE_FINAL_BOSS &&
        ctx->final_boss.alive &&
        ps_in_circle_x(ps_player_center_x(ctx), ps_boss_center_x(&ctx->final_boss), MAGE_SKILL_RANGE)) {
        ctx->final_boss.freeze_until_tick = now + MAGE_FREEZE_MS + MAGE_SLOW_MS;
        affected = 1;
    }

    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        if (!ctx->enemy_minions[i].active) continue;
        if (ps_in_circle_x(ps_player_center_x(ctx), ps_minion_center_x(&ctx->enemy_minions[i]), MAGE_SKILL_RANGE)) {
            ctx->enemy_minions[i].freeze_until_tick = now + MAGE_FREEZE_MS;
            ctx->enemy_minions[i].slow_until_tick = now + MAGE_FREEZE_MS + MAGE_SLOW_MS;
            affected = 1;
        }
    }

    if (!affected) {
        ps_set_feedback(ctx, "NO TARGET", COL_ENEMY, 0);
        return;
    }

    ctx->last_player_skill_tick = now;
    ps_skill_beep();
    ps_set_feedback(ctx, "FREEZE", COL_MAGE, 0);
    ps_start_attack_effect(ctx, EFFECT_MAGE, 1, ps_player_center_x(ctx) + MAGE_SKILL_RANGE);
}

static void ps_handle_player_auto_attack(PixelSiegeContext* ctx, uint32_t now) {
    AttackTarget target;

    if (!ps_attack_ready(ctx, now)) return;

    target = ps_select_target(ctx, 0);
    if (target.type == TARGET_NONE) return;

    ctx->last_player_attack_tick = now;
    ps_do_basic_attack(ctx, target);
}

static void ps_handle_player_skill(PixelSiegeContext* ctx, uint32_t now) {
    if (ctx->player_level < 2) {
        ps_set_feedback(ctx, "LV2 SKILL", COL_ENEMY, 0);
        return;
    }

    if (!ps_skill_ready(ctx, now)) {
        ps_set_feedback(ctx, "COOLDOWN", COL_ENEMY, 0);
        return;
    }

    switch (ctx->selected_hero) {
        case HERO_ARCHER: ps_do_archer_skill(ctx, now); break;
        case HERO_MAGE:   ps_do_mage_skill(ctx, now); break;
        case HERO_WARRIOR:
        default:          ps_do_execute(ctx, ps_select_target(ctx, 1)); break;
    }
}

/* ---------- player heal ---------- */
static uint32_t ps_heal_remaining_ms(const PixelSiegeContext* ctx, uint32_t now) {
    if ((now - ctx->last_player_heal_tick) >= PLAYER_HEAL_CD_MS) return 0U;
    return PLAYER_HEAL_CD_MS - (now - ctx->last_player_heal_tick);
}

/* Manual heal button. */
static void ps_handle_player_heal(PixelSiegeContext* ctx, uint32_t now) {
    uint32_t remain;
    uint8_t missing_hp;

    if (ctx->player_dead) return;

    remain = ps_heal_remaining_ms(ctx, now);
    if (remain != 0U) {
        ps_set_feedback(ctx, "HEAL CD", COL_GOOD, 0);
        return;
    }

    if (ctx->player.hp >= ctx->player.max_hp) {
        ps_set_feedback(ctx, "HP FULL", COL_GOOD, 0);
        return;
    }

    missing_hp = (uint8_t)(ctx->player.max_hp - ctx->player.hp);
    if (missing_hp == 0U) return;

    ctx->last_player_heal_tick = now;
    ctx->player_heal_effect_until_tick = now + PLAYER_HEAL_EFFECT_MS;

    if ((uint16_t)ctx->player.hp + PLAYER_HEAL_AMOUNT > ctx->player.max_hp) {
        ctx->player.hp = ctx->player.max_hp;
    } else {
        ctx->player.hp = (uint8_t)(ctx->player.hp + PLAYER_HEAL_AMOUNT);
    }

    ctx->player_hit_flash_until_tick = now + PLAYER_HEAL_EFFECT_MS;
    ctx->fountain_flash_until_tick = now + PLAYER_HEAL_EFFECT_MS;
    ps_set_feedback(ctx, "HEAL", COL_GOOD, 0);
    ps_confirm_beep();
}


/* ---------- render helpers ---------- */

static void ps_draw_hp_bar(int16_t x, int16_t y, uint16_t width,
                           uint8_t hp, uint8_t max_hp,
                           uint8_t border_colour, uint8_t fill_colour) {
    uint16_t inner_width;
    uint16_t fill_width;

    if (max_hp == 0 || width < 4) return;

    inner_width = width - 2;
    fill_width = (uint16_t)(((uint32_t)hp * inner_width) / max_hp);

    LCD_Draw_Rect(x, y, width, 4, border_colour, 0);
    if (fill_width > 0) {
        LCD_Draw_Rect(x + 1, y + 1, fill_width, 2, fill_colour, 1);
    }
}

static void ps_draw_player_sprite(const PixelSiegeContext* ctx, uint8_t colour) {
    int16_t sx = ps_world_to_screen_x(ctx, ctx->player.x);
    int16_t y = ctx->player.y;

    if (!ps_visible_world_x(ctx, ctx->player.x, 24)) return;

    ps_fill_box(sx + 5, y + 1, 8, 6, colour);
    ps_fill_box(sx + 3, y + 7, 12, 10, colour);
    ps_fill_box(sx + 1, y + 10, 4, 5, colour);
    ps_fill_box(sx + 13, y + 10, 4, 5, colour);
    ps_fill_box(sx + 3, y + 17, 5, 7, colour);
    ps_fill_box(sx + 10, y + 17, 5, 7, colour);

    ps_fill_box(sx + 7, y + 3, 2, 2, COL_TEXT);
    ps_fill_box(sx + 11, y + 3, 2, 2, COL_TEXT);

    switch (ctx->selected_hero) {
        case HERO_ARCHER:
            ps_fill_box(sx + 16, y + 8, 3, 12, COL_ATTACK);
            ps_fill_box(sx + 18, y + 10, 4, 3, COL_ATTACK);
            ps_fill_box(sx + 18, y + 15, 4, 3, COL_ATTACK);
            break;
        case HERO_MAGE:
            ps_fill_box(sx + 4, y - 5, 10, 5, COL_MAGE);
            ps_fill_box(sx + 7, y - 9, 4, 4, COL_MAGE);
            ps_fill_box(sx + 16, y + 5, 3, 17, COL_MAGE);
            ps_fill_box(sx + 15, y + 3, 5, 5, COL_MAGE);
            break;
        case HERO_WARRIOR:
        default:
            ps_fill_box(sx + 16, y + 5, 4, 16, COL_ATTACK);
            ps_fill_box(sx + 15, y + 4, 6, 4, COL_ATTACK);
            break;
    }
}

/* ---------- boss visual helpers ---------- */
static uint8_t ps_boss_body_colour(const EnemyBoss* boss) {
    if (boss->kind == BOSS_KIND_MINI_RAPID) return COL_ORANGE;
    if (boss->kind == BOSS_KIND_MINI_CONTROL) return COL_PURPLE;
    return COL_DARK_RED;
}

static uint8_t ps_boss_accent_colour(const EnemyBoss* boss) {
    if (boss->kind == BOSS_KIND_MINI_RAPID) return COL_ATTACK;
    if (boss->kind == BOSS_KIND_MINI_CONTROL) return COL_MAGE;
    return COL_BROWN;
}

static void ps_render_ice_base_screen(int16_t sx, int16_t y, int16_t w) {
    /* White ice version: White(1) with Grey(15) shadow. */
    ps_fill_box(sx - 2, y + 24, w + 4, 4, COL_ICE);
    ps_fill_box(sx + 2, y + 21, w - 4, 3, COL_ICE);
    ps_fill_box(sx + 5, y + 18, 4, 4, COL_ICE_HIGHLIGHT);
    ps_fill_box(sx + w - 9, y + 18, 4, 4, COL_ICE_HIGHLIGHT);
    ps_fill_box(sx + 3, y + 27, w - 6, 2, COL_ICE_SHADE);
}


static void ps_render_boss_cast_effect(const EnemyBoss* boss, int16_t sx, int16_t y, uint8_t big) {
    uint32_t now = HAL_GetTick();
    uint8_t body = ps_boss_body_colour(boss);
    uint8_t accent = ps_boss_accent_colour(boss);

    if ((now - boss->last_attack_tick) < 230U) {
        if (boss->kind == BOSS_KIND_MINI_RAPID) {
            ps_fill_box(sx - 10, y + 8, 10, 4, accent);
            ps_fill_box(sx - 14, y + 5, 6, 10, accent);
            ps_fill_box(sx + 18, y + 7, 8, 5, COL_ORANGE);
        } else if (boss->kind == BOSS_KIND_MINI_CONTROL) {
            LCD_Draw_Circle(sx + 10, y + 12, big ? 18 : 14, COL_PURPLE, 0);
            LCD_Draw_Circle(sx + 10, y + 12, big ? 13 : 10, COL_MAGE, 0);
            ps_fill_box(sx + 7, y + 5, 6, 14, COL_PURPLE);
            ps_fill_box(sx + 3, y + 10, 14, 5, COL_MAGE);
        } else {
            ps_fill_box(sx - 13, y + 13, 48, 5, COL_DARK_RED);
            ps_fill_box(sx - 7, y + 7, 36, 17, COL_ORANGE);
            ps_fill_box(sx - 3, y + 10, 28, 11, body);
        }
    }

    if (boss->kind == BOSS_KIND_FINAL && (now - boss->last_special_tick) < 520U) {
        LCD_Draw_Circle(sx + 11, y + 18, 26, COL_ORANGE, 0);
        LCD_Draw_Circle(sx + 11, y + 18, 33, COL_DARK_RED, 0);
        ps_fill_box(sx - 24, y + 16, 70, 5, COL_BROWN);
    }
}

static void ps_draw_boss_sprite(const PixelSiegeContext* ctx, const EnemyBoss* boss, uint8_t colour, uint8_t big) {
    int16_t sx = ps_world_to_screen_x(ctx, boss->x);
    int16_t y = boss->y;
    uint8_t body;
    uint8_t accent;

    if (!boss->alive || !ps_visible_world_x(ctx, boss->x, 34)) return;

    body = (colour == COL_HIT_FLASH) ? COL_HIT_FLASH : ps_boss_body_colour(boss);
    accent = ps_boss_accent_colour(boss);

    if (HAL_GetTick() < boss->freeze_until_tick) {
        ps_render_ice_base_screen(sx, y, big ? 24 : 20);
    }

    ps_render_boss_cast_effect(boss, sx, y, big);

    if (boss->kind == BOSS_KIND_MINI_RAPID) {
        ps_fill_box(sx + 4, y + 1, 10, 6, body);
        ps_fill_box(sx + 2, y + 7, 15, 11, body);
        ps_fill_box(sx + 1, y + 18, 17, 7, body);
        ps_fill_box(sx + 4, y + 25, 4, 5, body);
        ps_fill_box(sx + 12, y + 25, 4, 5, body);
        ps_fill_box(sx + 0, y - 2, 5, 5, accent);
        ps_fill_box(sx + 14, y - 2, 5, 5, accent);
        ps_fill_box(sx + 17, y + 10, 9, 5, accent);
        ps_fill_box(sx + 23, y + 8, 5, 9, accent);
        ps_fill_box(sx + 6, y + 10, 3, 3, COL_TEXT);
        ps_fill_box(sx + 12, y + 10, 3, 3, COL_TEXT);
        return;
    }

    if (boss->kind == BOSS_KIND_MINI_CONTROL) {
        ps_fill_box(sx + 5, y + 0, 10, 6, body);
        ps_fill_box(sx + 2, y + 6, 16, 14, body);
        ps_fill_box(sx + 4, y + 20, 12, 8, body);
        ps_fill_box(sx + 0, y + 11, 5, 9, accent);
        ps_fill_box(sx + 17, y + 5, 4, 24, COL_BROWN);
        ps_fill_box(sx + 15, y + 2, 8, 8, accent);
        ps_fill_box(sx + 7, y + 10, 3, 3, COL_TEXT);
        ps_fill_box(sx + 12, y + 10, 3, 3, COL_TEXT);
        ps_fill_box(sx + 8, y + 16, 6, 2, COL_TEXT);
        return;
    }

    ps_fill_box(sx + 5, y + 0, 14, 7, body);
    ps_fill_box(sx + 2, y + 7, 20, 13, body);
    ps_fill_box(sx - 1, y + 20, 26, 12, body);
    ps_fill_box(sx + 3, y + 32, 6, 8, body);
    ps_fill_box(sx + 15, y + 32, 6, 8, body);
    ps_fill_box(sx + 1, y - 5, 5, 6, accent);
    ps_fill_box(sx + 10, y - 7, 5, 8, COL_ORANGE);
    ps_fill_box(sx + 19, y - 5, 5, 6, accent);
    ps_fill_box(sx - 4, y + 10, 6, 13, COL_BROWN);
    ps_fill_box(sx + 22, y + 10, 6, 13, COL_BROWN);
    ps_fill_box(sx + 7, y + 10, 3, 3, COL_TEXT);
    ps_fill_box(sx + 16, y + 10, 3, 3, COL_TEXT);
    ps_fill_box(sx + 9, y + 18, 8, 3, COL_ORANGE);
}


static void ps_draw_tower_sprite(const PixelSiegeContext* ctx, const EnemyTowerLike* tower, uint8_t colour) {
    int16_t sx = ps_world_to_screen_x(ctx, tower->x);
    int16_t y = tower->y;

    if (!ps_visible_world_x(ctx, tower->x, 32)) return;

    ps_fill_box(sx + 1, y + 30, 24, 8, colour);
    ps_fill_box(sx + 5, y + 12, 16, 20, colour);
    ps_fill_box(sx + 2, y + 6, 22, 8, colour);
    ps_fill_box(sx + 5, y + 0, 4, 7, colour);
    ps_fill_box(sx + 12, y - 2, 4, 9, colour);
    ps_fill_box(sx + 19, y + 0, 4, 7, colour);
    ps_fill_box(sx + 10, y + 18, 6, 8, COL_TEXT);
}

static void ps_draw_crystal_sprite(const PixelSiegeContext* ctx, const EnemyTowerLike* crystal, uint8_t colour) {
    int16_t sx = ps_world_to_screen_x(ctx, crystal->x);
    int16_t y = crystal->y;

    if (!crystal->alive || !ps_visible_world_x(ctx, crystal->x, 28)) return;

    ps_fill_box(sx + 9, y + 0, 8, 6, colour);
    ps_fill_box(sx + 5, y + 6, 16, 8, colour);
    ps_fill_box(sx + 2, y + 14, 22, 8, colour);
    ps_fill_box(sx + 6, y + 22, 14, 7, colour);
    ps_fill_box(sx + 10, y + 29, 6, 5, colour);
    ps_fill_box(sx + 5, y + 35, 16, 5, COL_TOWER);
}

static void ps_draw_fountain(const PixelSiegeContext* ctx) {
    int16_t sx = ps_world_to_screen_x(ctx, FOUNTAIN_X);
    uint32_t phase = (HAL_GetTick() / 160U) % 3U;
    uint8_t water = (HAL_GetTick() < ctx->fountain_flash_until_tick) ? COL_HIT_FLASH : COL_WATER;

    if (!ps_visible_world_x(ctx, FOUNTAIN_X, 28)) return;

    ps_fill_box(sx - 14, FOUNTAIN_Y + 14, 28, 7, COL_TOWER);
    ps_fill_box(sx - 10, FOUNTAIN_Y + 8, 20, 7, COL_TOWER);

    ps_fill_box(sx - 9, FOUNTAIN_Y + 5, 18, 8, water);
    ps_fill_box(sx - 5, FOUNTAIN_Y + 1, 10, 5, water);

    ps_fill_box(sx - 2, FOUNTAIN_Y - 14 + (int16_t)phase * 2, 4, 10, water);
    ps_fill_box(sx - 7, FOUNTAIN_Y - 5 + (int16_t)((phase + 1U) % 3U) * 2, 3, 8, water);
    ps_fill_box(sx + 5, FOUNTAIN_Y - 3 + (int16_t)((phase + 2U) % 3U) * 2, 3, 7, water);

    if (ps_in_circle_x(ps_player_center_x(ctx), FOUNTAIN_X, FOUNTAIN_RANGE)) {
        ps_fill_box(sx - 2, FOUNTAIN_Y - 24, 4, 12, COL_GOOD);
        ps_fill_box(sx - 6, FOUNTAIN_Y - 20, 12, 4, COL_GOOD);
    }
}


static void ps_render_world_background(const PixelSiegeContext* ctx) {
    /* Muted map palette.
     * I kept the lane readable and avoided very bright colours in the grass
     * so the player, minions and attack effects stand out more clearly.
     */
    int16_t x;
    uint8_t grass = 9U;
    uint8_t grass_hi = 13U;
    uint8_t road = 14U;
    uint8_t road_hi = 15U;
    uint8_t road_shadow = 10U;
    uint8_t wall = 15U;
    int16_t scroll24 = (int16_t)(ctx->camera_x % 24);
    int16_t scroll48 = (int16_t)(ctx->camera_x % 48);

    LCD_Fill_Buffer(0);

    /* full dark grass field */
    ps_fill_box(0, BATTLEFIELD_Y, SCREEN_W, BATTLEFIELD_H, grass);

    /* layered top/bottom grass banks; blocky, not noisy dots */
    ps_fill_box(0, BATTLEFIELD_Y, SCREEN_W, 8, 10U);
    ps_fill_box(0, BATTLEFIELD_Y + 8, SCREEN_W, 8, grass);
    ps_fill_box(0, BATTLEFIELD_Y + BATTLEFIELD_H - 14, SCREEN_W, 14, 10U);
    ps_fill_box(0, BATTLEFIELD_Y + BATTLEFIELD_H - 20, SCREEN_W, 6, grass);

    for (x = -scroll48; x < SCREEN_W; x += 48) {
        ps_fill_box(x + 4,  BATTLEFIELD_Y + 18, 24, 5, grass_hi);
        ps_fill_box(x + 12, BATTLEFIELD_Y + 23, 18, 4, grass_hi);
        ps_fill_box(x + 30, BATTLEFIELD_Y + 18, 10, 8, grass_hi);

        ps_fill_box(x + 8,  BATTLEFIELD_Y + BATTLEFIELD_H - 34, 28, 5, grass_hi);
        ps_fill_box(x + 16, BATTLEFIELD_Y + BATTLEFIELD_H - 39, 14, 5, grass_hi);
    }

    /* road: wider readable lane with muted earth tones */
    ps_fill_box(0, ROAD_Y - 7, SCREEN_W, 3, wall);
    ps_fill_box(0, ROAD_Y - 4, SCREEN_W, 4, road_shadow);
    ps_fill_box(0, ROAD_Y, SCREEN_W, ROAD_H, road);
    ps_fill_box(0, ROAD_Y + ROAD_H, SCREEN_W, 4, road_shadow);
    ps_fill_box(0, ROAD_Y + ROAD_H + 4, SCREEN_W, 3, wall);

    /* soft road centre and slab structure */
    ps_fill_box(0, ROAD_Y + 10, SCREEN_W, 6, road_hi);
    for (x = -scroll24; x < SCREEN_W; x += 24) {
        ps_fill_box(x + 2, ROAD_Y + 4,  14, 4, road_hi);
        ps_fill_box(x + 10, ROAD_Y + 17, 12, 4, road_shadow);
    }

    /* edge bushes as coherent clusters, not scatter pixels */
    for (x = -scroll48; x < SCREEN_W; x += 56) {
        ps_fill_box(x + 3,  ROAD_Y - 18, 10, 7, grass_hi);
        ps_fill_box(x + 11, ROAD_Y - 21, 13, 10, grass_hi);
        ps_fill_box(x + 23, ROAD_Y - 16, 9, 5, grass_hi);

        ps_fill_box(x + 10, ROAD_Y + ROAD_H + 12, 12, 8, grass_hi);
        ps_fill_box(x + 20, ROAD_Y + ROAD_H + 9, 14, 11, grass_hi);
        ps_fill_box(x + 34, ROAD_Y + ROAD_H + 14, 8, 6, grass_hi);
    }

    /* bases under towers */
    if (ps_visible_world_x(ctx, FRIEND_TOWER_X, 32)) {
        int16_t sx = ps_world_to_screen_x(ctx, FRIEND_TOWER_X);
        ps_fill_box(sx - 8, FRIEND_TOWER_Y + 35, 36, 6, wall);
        ps_fill_box(sx - 4, FRIEND_TOWER_Y + 41, 28, 4, road_shadow);
    }

    if (ps_visible_world_x(ctx, ENEMY_TOWER_X, 32)) {
        int16_t sx = ps_world_to_screen_x(ctx, ENEMY_TOWER_X);
        ps_fill_box(sx - 6, ENEMY_TOWER_Y + 35, 36, 6, wall);
        ps_fill_box(sx - 2, ENEMY_TOWER_Y + 41, 28, 4, road_shadow);
    }
}


static void render_feedback(const PixelSiegeContext* ctx) {
    char dmg_line[24];

    if (HAL_GetTick() >= ctx->feedback.until_tick) return;

    LCD_printString(ctx->feedback.text, 84, 72, ctx->feedback.colour, 2);
    if (ctx->feedback.damage == 0) return;

    snprintf(dmg_line, sizeof(dmg_line), "-%d HP", ctx->feedback.damage);
    LCD_printString(dmg_line, 90, 92, ctx->feedback.colour, 1);
}

static void ps_render_minion_bars(const PixelSiegeContext* ctx) {
    int i;

    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        if (ctx->player_minions[i].active && ps_visible_world_x(ctx, ctx->player_minions[i].x, 14)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->player_minions[i].x);
            ps_draw_hp_bar(sx + 1, ctx->player_minions[i].y - 3, 10,
                           ctx->player_minions[i].hp, ctx->player_minions[i].max_hp,
                           COL_TEXT, COL_PLAYER);
        }
    }

    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        if (ctx->enemy_minions[i].active && ps_visible_world_x(ctx, ctx->enemy_minions[i].x, 14)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->enemy_minions[i].x);
            ps_draw_hp_bar(sx + 1, ctx->enemy_minions[i].y - 3, 10,
                           ctx->enemy_minions[i].hp, ctx->enemy_minions[i].max_hp,
                           COL_TEXT, COL_ENEMY);
        }
    }
}

static void ps_draw_minion_sprite(const PixelSiegeContext* ctx, const SimpleMinion* minion, uint8_t colour, uint8_t enemy_side) {
    int16_t sx = ps_world_to_screen_x(ctx, minion->x);
    int16_t y = minion->y + 5;

    if (!ps_visible_world_x(ctx, minion->x, 14)) return;

    if (HAL_GetTick() < minion->freeze_until_tick) {
        ps_render_ice_base_screen(sx, y - 2, 12);
    }

    if (minion->kind) {
        ps_fill_box(sx + 3, y + 0, 6, 4, colour);
        ps_fill_box(sx + 2, y + 4, 8, 5, colour);
        ps_fill_box(sx + 1, y + 9, 3, 2, colour);
        ps_fill_box(sx + 8, y + 9, 3, 2, colour);
        ps_fill_box(sx + 4, y - 2, 4, 2, COL_ATTACK);
    } else {
        ps_fill_box(sx + 4, y + 1, 5, 4, colour);
        ps_fill_box(sx + 3, y + 5, 7, 4, colour);
        ps_fill_box(sx + 2, y + 9, 3, 2, colour);
        ps_fill_box(sx + 8, y + 9, 3, 2, colour);
    }

    if (enemy_side) {
        ps_fill_box(sx + 4, y + 2, 2, 2, COL_TEXT);
    } else {
        ps_fill_box(sx + 7, y + 2, 2, 2, COL_TEXT);
    }
}


static void render_minions(const PixelSiegeContext* ctx) {
    int i;

    for (i = 0; i < MAX_PLAYER_MINIONS; i++) {
        if (ctx->player_minions[i].active && ps_visible_world_x(ctx, ctx->player_minions[i].x, 18)) {
            uint8_t colour = (HAL_GetTick() < ctx->player_minions[i].hit_flash_until_tick)
                                 ? COL_HIT_FLASH
                                 : (ctx->player_minions[i].kind ? COL_GOOD : COL_PLAYER);
            ps_draw_minion_sprite(ctx, &ctx->player_minions[i], colour, 0);
        }
    }

    for (i = 0; i < MAX_ENEMY_MINIONS; i++) {
        if (ctx->enemy_minions[i].active && ps_visible_world_x(ctx, ctx->enemy_minions[i].x, 18)) {
            uint8_t colour = (HAL_GetTick() < ctx->enemy_minions[i].hit_flash_until_tick)
                                 ? COL_HIT_FLASH
                                 : (ctx->enemy_minions[i].kind ? COL_ATTACK : COL_ENEMY);
            ps_draw_minion_sprite(ctx, &ctx->enemy_minions[i], colour, 1);
        }
    }

    ps_render_minion_bars(ctx);
}

static void ps_render_range_hint(const PixelSiegeContext* ctx) {
    int16_t sx = ps_world_to_screen_x(ctx, ps_player_center_x(ctx));
    int16_t cy = ctx->player.y + 8;
    int16_t r = (int16_t)ps_player_attack_range(ctx);

    ps_fill_box(sx - r, cy - 2, 10, 4, COL_ATTACK);
    ps_fill_box(sx + r - 10, cy - 2, 10, 4, COL_ATTACK);
    ps_fill_box(sx - 2, cy - r, 4, 10, COL_ATTACK);
    ps_fill_box(sx - 2, cy + r - 10, 4, 10, COL_ATTACK);
    ps_fill_box(sx - r + 8, cy - r + 8, 6, 4, COL_ATTACK);
    ps_fill_box(sx + r - 14, cy - r + 8, 6, 4, COL_ATTACK);
    ps_fill_box(sx - r + 8, cy + r - 12, 6, 4, COL_ATTACK);
    ps_fill_box(sx + r - 14, cy + r - 12, 6, 4, COL_ATTACK);
}

static void ps_render_objective_marker(const PixelSiegeContext* ctx) {
    AttackTarget target = ps_select_target(ctx, 0);

    switch (target.type) {
        case TARGET_ENEMY_MINION:
            if (target.index >= 0 && ctx->enemy_minions[target.index].active && ps_visible_world_x(ctx, ctx->enemy_minions[target.index].x, 12)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->enemy_minions[target.index].x);
                LCD_printString("v", sx + 5, ctx->enemy_minions[target.index].y - 14, COL_ATTACK, 1);
            }
            break;

        case TARGET_MINI_BOSS_1:
            if (ps_visible_world_x(ctx, ctx->mini_boss_1.x, 20)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->mini_boss_1.x);
                LCD_printString("v", sx + 6, ctx->mini_boss_1.y - 14, COL_ATTACK, 1);
            }
            break;

        case TARGET_MINI_BOSS_2:
            if (ps_visible_world_x(ctx, ctx->mini_boss_2.x, 20)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->mini_boss_2.x);
                LCD_printString("v", sx + 6, ctx->mini_boss_2.y - 14, COL_ATTACK, 1);
            }
            break;

        case TARGET_TOWER:
            if (ps_visible_world_x(ctx, ctx->tower.x, 24)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->tower.x);
                LCD_printString("v", sx + 8, ctx->tower.y - 14, COL_ATTACK, 1);
            }
            break;

        case TARGET_FINAL_BOSS:
            if (ps_visible_world_x(ctx, ctx->final_boss.x, 24)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->final_boss.x);
                LCD_printString("v", sx + 8, ctx->final_boss.y - 14, COL_ATTACK, 1);
            }
            break;

        case TARGET_CRYSTAL:
            if (ps_visible_world_x(ctx, ctx->crystal.x, 24)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->crystal.x);
                LCD_printString("v", sx + 8, ctx->crystal.y - 14, COL_ATTACK, 1);
            }
            break;

        default:
            break;
    }
}

static uint32_t ps_skill_remaining_ms(const PixelSiegeContext* ctx, uint32_t now) {
    uint32_t cd = ps_player_skill_cd(ctx);
    if ((now - ctx->last_player_skill_tick) >= cd) return 0;
    return cd - (now - ctx->last_player_skill_tick);
}


static void ps_render_skill_icon(const PixelSiegeContext* ctx) {
    /* Thick pixel icons are easier to read on the small LCD.
     * I avoided thin outlines because they flicker or disappear at this size.
     */
    uint32_t now = HAL_GetTick();
    uint32_t remain = ps_skill_remaining_ms(ctx, now);
    uint32_t cd = ps_player_skill_cd(ctx);
    uint16_t progress = 0;
    int16_t x = 6;
    int16_t y = 203;
    uint8_t panel = 10U;
    uint8_t panel_hi = 15U;
    uint8_t shadow = 0U;
    uint8_t ready = 13U;

    if (cd == 0U) cd = 1U;
    if (remain == 0U) {
        progress = 38U;
    } else if (remain < cd) {
        progress = (uint16_t)(((cd - remain) * 38U) / cd);
    }

    /* chunky card */
    ps_fill_box(x, y, 44, 34, shadow);
    ps_fill_box(x + 1, y + 1, 42, 32, panel_hi);
    ps_fill_box(x + 4, y + 4, 36, 25, panel);
    ps_fill_box(x + 6, y + 6, 32, 21, (remain == 0U) ? 12U : 10U);

    switch (ctx->selected_hero) {
        case HERO_ARCHER:
            /* cute archer hood + thick bow + arrow */
            ps_fill_box(x + 9,  y + 10, 13, 13, 4U);
            ps_fill_box(x + 12, y + 7,  8,  5, 4U);
            ps_fill_box(x + 11, y + 13, 3,  3, 1U);
            ps_fill_box(x + 17, y + 13, 3,  3, 1U);
            ps_fill_box(x + 13, y + 19, 7,  2, 14U);
            ps_fill_box(x + 27, y + 8,  5,  4, 14U);
            ps_fill_box(x + 25, y + 12, 4,  4, 14U);
            ps_fill_box(x + 24, y + 16, 5,  4, 14U);
            ps_fill_box(x + 29, y + 13, 9,  3, 1U);
            ps_fill_box(x + 35, y + 11, 3,  7, 1U);
            break;

        case HERO_MAGE:
            /* wizard hat + fat ice crystal/orb */
            ps_fill_box(x + 10, y + 18, 20, 5, 12U);
            ps_fill_box(x + 13, y + 13, 15, 6, 12U);
            ps_fill_box(x + 16, y + 8,  10, 6, 12U);
            ps_fill_box(x + 19, y + 5,  5,  4, 12U);
            ps_fill_box(x + 12, y + 22, 18, 3, 13U);
            ps_fill_box(x + 15, y + 15, 3,  3, 1U);
            ps_fill_box(x + 23, y + 15, 3,  3, 1U);
            ps_fill_box(x + 32, y + 9,  5,  11, 13U);
            ps_fill_box(x + 29, y + 12, 11, 5,  13U);
            ps_fill_box(x + 34, y + 7,  2,  15, 1U);
            ps_fill_box(x + 30, y + 14, 9,  2,  1U);
            break;

        case HERO_WARRIOR:
        default:
            /* shield face + sword/helmet */
            ps_fill_box(x + 9,  y + 9,  17, 14, 11U);
            ps_fill_box(x + 12, y + 6,  11, 5,  14U);
            ps_fill_box(x + 10, y + 20, 15, 5,  14U);
            ps_fill_box(x + 12, y + 13, 3,  3,  1U);
            ps_fill_box(x + 20, y + 13, 3,  3,  1U);
            ps_fill_box(x + 15, y + 18, 6,  2,  0U);
            ps_fill_box(x + 30, y + 6,  4,  18, 15U);
            ps_fill_box(x + 27, y + 9,  10, 4,  15U);
            ps_fill_box(x + 31, y + 3,  2,  5,  1U);
            ps_fill_box(x + 28, y + 23, 8,  3,  11U);
            break;
    }

    /* cooldown bar only; no tiny CD/RDY words */
    ps_fill_box(x + 3, y + 29, 38, 3, 0U);
    if (progress > 0U) {
        ps_fill_box(x + 3, y + 29, (int16_t)progress, 3, ready);
    }
    if (ctx->player_level < 2) {
        ps_fill_box(x + 18, y + 14, 8, 8, 0U);
        ps_fill_box(x + 20, y + 11, 4, 5, panel_hi);
        ps_fill_box(x + 19, y + 15, 6, 5, panel_hi);
    }
}


static void ps_render_recall_effect(const PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    uint32_t elapsed;
    int16_t sx;
    int16_t base_y;
    int16_t h;
    int16_t flicker;

    if (!ctx->recall_active) return;

    elapsed = now - ctx->recall_start_tick;
    if (elapsed > RECALL_CAST_MS) elapsed = RECALL_CAST_MS;

    sx = ps_world_to_screen_x(ctx, ps_player_center_x(ctx));
    base_y = ctx->player.y + 24;
    h = (int16_t)(18 + (elapsed * 56U) / RECALL_CAST_MS);
    flicker = (int16_t)((now / 120U) % 3U);

    if (!ps_visible_world_x(ctx, ps_player_center_x(ctx), 40)) return;

    ps_fill_box(sx - 7, base_y - h, 14, h, COL_WATER);
    ps_fill_box(sx - 11, base_y - h + 8 + flicker, 4, h > 16 ? h - 16 : 4, COL_HIT_FLASH);
    ps_fill_box(sx + 7, base_y - h + 4, 4, h > 18 ? h - 18 : 4, COL_HIT_FLASH);

    ps_fill_box(sx - 14, base_y - 4, 28, 4, COL_WATER);
    ps_fill_box(sx - 10, base_y - 9, 20, 5, COL_WATER);
}

static void ps_render_speed_boost_effect(const PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    int16_t sx;
    int16_t y;

    if (now >= ctx->recall_speed_boost_until_tick) return;
    if (!ps_visible_world_x(ctx, ctx->player.x, 28)) return;

    sx = ps_world_to_screen_x(ctx, ctx->player.x);
    y = ctx->player.y;

    ps_fill_box(sx - 12, y + 8, 8, 3, COL_WATER);
    ps_fill_box(sx - 18, y + 14, 10, 3, COL_WATER);
    ps_fill_box(sx - 10, y + 20, 6, 3, COL_WATER);
}

/* ---------- heal and projectile rendering ---------- */
static void ps_draw_plus(int16_t x, int16_t y, uint8_t colour) {
    ps_fill_box(x + 3, y, 3, 9, colour);
    ps_fill_box(x, y + 3, 9, 3, colour);
}

static void ps_render_player_heal_effect(const PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    int16_t sx;
    int16_t y;
    int16_t bob;

    if (now >= ctx->player_heal_effect_until_tick) return;
    if (!ps_visible_world_x(ctx, ctx->player.x, 28)) return;

    sx = ps_world_to_screen_x(ctx, ctx->player.x);
    y = ctx->player.y;
    bob = (int16_t)((now / 90U) % 6U);

    ps_draw_plus(sx - 8, y - 12 - bob, COL_GOOD);
    ps_draw_plus(sx + 14, y - 8 - ((bob + 3) % 6), COL_TEXT);
    ps_draw_plus(sx + 3, y - 20 + ((bob + 2) % 5), COL_GOOD);
    ps_fill_box(sx - 2, y + 24, 24, 4, COL_GOOD);
}

static void ps_render_heal_icon(const PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    uint32_t remain = ps_heal_remaining_ms(ctx, now);
    uint16_t progress = 0U;
    int16_t x = 56;
    int16_t y = 203;

    /* Icon only: no text inside this square. */
    ps_fill_box(x, y, 36, 34, COL_TEXT);
    ps_fill_box(x + 2, y + 2, 32, 30, (remain == 0U) ? COL_DARK_GREEN : 0);

    ps_fill_box(x + 14, y + 7, 8, 20, COL_TEXT);
    ps_fill_box(x + 8, y + 13, 20, 8, COL_TEXT);
    ps_fill_box(x + 16, y + 9, 4, 16, COL_GOOD);
    ps_fill_box(x + 10, y + 15, 16, 4, COL_GOOD);

    ps_fill_box(x + 3, y + 29, 30, 3, COL_TEXT);
    if (remain == 0U) {
        progress = 30U;
    } else if (remain < PLAYER_HEAL_CD_MS) {
        progress = (uint16_t)(((PLAYER_HEAL_CD_MS - remain) * 30U) / PLAYER_HEAL_CD_MS);
    }
    if (progress > 0U) {
        ps_fill_box(x + 3, y + 29, (int16_t)progress, 3, COL_GOOD);
    }
}


static void ps_render_projectiles(const PixelSiegeContext* ctx) {
    int i;

    for (i = 0; i < MAX_ENEMY_PROJECTILES; i++) {
        const SimpleProjectile* p = &ctx->projectiles[i];
        int16_t sx;

        if (!p->active || !ps_visible_world_x(ctx, p->x, 12)) continue;

        sx = ps_world_to_screen_x(ctx, p->x);

        if (p->effect == PROJ_EFFECT_PLAYER_FREEZE || p->effect == PROJ_EFFECT_MINION_FREEZE ||
            p->effect == PROJ_EFFECT_PLAYER_SLOW || p->effect == PROJ_EFFECT_MINION_SLOW) {
            ps_fill_box(sx - 5, p->y - 5, 10, 10, COL_PURPLE);
            ps_fill_box(sx - 8, p->y - 2, 16, 4, COL_TEXT);
            ps_fill_box(sx - 2, p->y - 8, 4, 16, COL_TEXT);
        } else if (p->damage >= 2U) {
            ps_fill_box(sx - 7, p->y - 5, 14, 10, COL_DARK_RED);
            ps_fill_box(sx - 10, p->y - 2, 20, 5, COL_ORANGE);
        } else {
            ps_fill_box(sx - 5, p->y - 4, 10, 8, COL_ORANGE);
            ps_fill_box(sx - 8, p->y - 2, 16, 4, p->colour);
        }
    }
}

/* ---------- screens ---------- */


static void render_welcome(void) {
    uint32_t now = HAL_GetTick();
    uint8_t pulse = ((now / 360U) % 2U) ? COL_TEAL : COL_TOWER;
    uint8_t soft = ((now / 520U) % 2U) ? COL_PURPLE : COL_GREY;
    uint8_t spark = ((now / 180U) % 2U) ? COL_ORANGE : COL_TEAL;
    int16_t drift = (int16_t)((now / 180U) % 5U);

    LCD_Fill_Buffer(0);

    LCD_Draw_Rect(0, 0, 240, 8, COL_BROWN, 1);
    LCD_Draw_Rect(0, 232, 240, 8, COL_BROWN, 1);
    LCD_Draw_Rect(0, 0, 8, 240, COL_BROWN, 1);
    LCD_Draw_Rect(232, 0, 8, 240, COL_BROWN, 1);

    LCD_printString("LAST ECHO", 43, 16, COL_TEXT, 3);
    LCD_printString("LAST ECHO", 44, 16, COL_TEXT, 3);

    LCD_Draw_Rect(20, 72, 200, 106, COL_GREY, 1);
    LCD_Draw_Rect(26, 78, 188, 94, 0, 1);
    LCD_Draw_Rect(26, 78, 188, 94, pulse, 0);
    LCD_Draw_Rect(32, 84, 176, 82, COL_BROWN, 0);

    LCD_printString("FACE THE", 46, 91, COL_TEXT, 3);
    LCD_printString("FACE THE", 47, 91, COL_TEXT, 3);

    LCD_printString("FINAL", 40, 135, COL_TEXT, 3);
    LCD_printString("FINAL", 41, 135, COL_TEXT, 3);
    LCD_printString("TRIAL", 116, 135, pulse, 3);
    LCD_printString("TRIAL", 117, 135, pulse, 3);

    LCD_Draw_Rect(14 + drift, 62, 44, 8, soft, 1);
    LCD_Draw_Rect(182 - drift, 62, 44, 8, soft, 1);
    LCD_Draw_Rect(14, 182 + drift, 54, 8, COL_PURPLE, 1);
    LCD_Draw_Rect(172, 182 - drift, 54, 8, COL_TEAL, 1);

    LCD_Draw_Rect(44, 190, 18, 10, spark, 1);
    LCD_Draw_Rect(178, 190, 18, 10, spark, 1);
    LCD_Draw_Rect(72 + drift, 198, 12, 8, COL_GREY, 1);
    LCD_Draw_Rect(156 - drift, 198, 12, 8, COL_GREY, 1);

    LCD_printString("BT3 CONTINUE   BT2 EXIT", 34, 222, COL_TEXT, 1);

    LCD_Refresh(&cfg0);
}

/* ---------- menu screen helpers ---------- */
#ifndef MENU_COL_BG
#define MENU_COL_BG             0
#endif
#ifndef MENU_COL_TEXT
#define MENU_COL_TEXT           1
#endif
#ifndef MENU_COL_GREEN
#define MENU_COL_GREEN          3
#endif
#ifndef MENU_COL_YELLOW
#define MENU_COL_YELLOW         5
#endif
#ifndef MENU_COL_ORANGE
#define MENU_COL_ORANGE         11
#endif
#ifndef MENU_COL_PURPLE
#define MENU_COL_PURPLE         12
#endif
#ifndef MENU_COL_TEAL
#define MENU_COL_TEAL           13
#endif
#ifndef MENU_COL_BROWN
#define MENU_COL_BROWN          14
#endif
#ifndef MENU_COL_GREY
#define MENU_COL_GREY           15
#endif

static void ps_menu_fill_panel(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t fill, uint8_t border) {
    LCD_Draw_Rect(x, y, w, h, border, 1);
    LCD_Draw_Rect(x + 2, y + 2, w - 4, h - 4, fill, 1);
    LCD_Draw_Rect(x + 2, y + 2, w - 4, h - 4, MENU_COL_TEXT, 0);
}

static void ps_menu_bold_text(const char* s, int16_t x, int16_t y, uint8_t colour, uint8_t size) {
    LCD_printString(s, x, y, colour, size);
    LCD_printString(s, x + 1, y, colour, size);
}

static uint8_t ps_menu_hero_colour(HeroType hero) {
    if (hero == HERO_ARCHER) return MENU_COL_ORANGE;
    if (hero == HERO_MAGE) return MENU_COL_TEAL;
    return MENU_COL_YELLOW;
}

static const char* ps_menu_hero_title(HeroType hero) {
    if (hero == HERO_ARCHER) return "ARCHER";
    if (hero == HERO_MAGE) return "MAGE";
    return "WARRIOR";
}

static const char* ps_menu_hero_role(HeroType hero) {
    if (hero == HERO_ARCHER) return "LONG RANGE";
    if (hero == HERO_MAGE) return "CONTROL";
    return "FRONT LINE";
}

static uint8_t ps_menu_hero_hp(HeroType hero) { return (hero == HERO_WARRIOR) ? 5U : ((hero == HERO_ARCHER) ? 3U : 2U); }
static uint8_t ps_menu_hero_atk(HeroType hero) { return (hero == HERO_WARRIOR) ? 5U : ((hero == HERO_ARCHER) ? 4U : 3U); }
static uint8_t ps_menu_hero_range(HeroType hero) { return (hero == HERO_ARCHER) ? 5U : ((hero == HERO_MAGE) ? 4U : 2U); }
static uint8_t ps_menu_hero_mana(HeroType hero) { return (hero == HERO_MAGE) ? 5U : ((hero == HERO_ARCHER) ? 3U : 2U); }

static void ps_menu_star_row(int16_t x, int16_t y, uint8_t count, uint8_t colour) {
    uint8_t i;
    for (i = 0U; i < 5U; ++i) {
        uint8_t c = (i < count) ? colour : MENU_COL_GREY;
        LCD_Draw_Rect(x + (int16_t)i * 9, y + 2, 7, 5, c, 1);
        LCD_Draw_Rect(x + (int16_t)i * 9 + 2, y, 3, 9, c, 1);
    }
}

static void ps_menu_stat_line(const char* label, int16_t x, int16_t y, uint8_t count, uint8_t colour) {
    LCD_printString(label, x, y, MENU_COL_TEXT, 1);
    ps_menu_star_row(x + 48, y - 1, count, colour);
}

static void ps_menu_draw_archer_portrait(int16_t x, int16_t y) {
    LCD_Draw_Rect(x + 18, y + 2, 22, 12, MENU_COL_ORANGE, 1);
    LCD_Draw_Rect(x + 14, y + 14, 30, 28, MENU_COL_PURPLE, 1);
    LCD_Draw_Rect(x + 20, y + 19, 5, 5, MENU_COL_TEXT, 1);
    LCD_Draw_Rect(x + 33, y + 19, 5, 5, MENU_COL_TEXT, 1);
    LCD_Draw_Rect(x + 44, y + 12, 7, 38, MENU_COL_ORANGE, 1);
    LCD_Draw_Rect(x + 48, y + 18, 25, 6, MENU_COL_ORANGE, 1);
    LCD_Draw_Rect(x + 66, y + 14, 8, 15, MENU_COL_YELLOW, 1);
}

static void ps_menu_draw_mage_portrait(int16_t x, int16_t y) {
    LCD_Draw_Rect(x + 16, y + 22, 30, 26, MENU_COL_TEAL, 1);
    LCD_Draw_Rect(x + 12, y + 14, 38, 8, MENU_COL_PURPLE, 1);
    LCD_Draw_Rect(x + 22, y + 2, 18, 16, MENU_COL_PURPLE, 1);
    LCD_Draw_Rect(x + 25, y + 26, 4, 4, MENU_COL_TEXT, 1);
    LCD_Draw_Rect(x + 36, y + 26, 4, 4, MENU_COL_TEXT, 1);
    LCD_Draw_Rect(x + 55, y + 10, 5, 42, MENU_COL_BROWN, 1);
    LCD_Draw_Rect(x + 49, y + 4, 17, 17, MENU_COL_TEAL, 1);
}

static void ps_menu_draw_warrior_portrait(int16_t x, int16_t y) {
    LCD_Draw_Rect(x + 17, y + 4, 28, 14, MENU_COL_GREY, 1);
    LCD_Draw_Rect(x + 14, y + 18, 34, 28, MENU_COL_YELLOW, 1);
    LCD_Draw_Rect(x + 21, y + 24, 5, 5, MENU_COL_BG, 1);
    LCD_Draw_Rect(x + 36, y + 24, 5, 5, MENU_COL_BG, 1);
    LCD_Draw_Rect(x + 53, y + 4, 8, 48, MENU_COL_TEXT, 1);
    LCD_Draw_Rect(x + 48, y + 9, 18, 8, MENU_COL_YELLOW, 1);
    LCD_Draw_Rect(x + 4, y + 19, 14, 27, MENU_COL_GREY, 1);
}

static void ps_menu_draw_hero_portrait(HeroType hero, int16_t x, int16_t y) {
    ps_menu_fill_panel(x - 5, y - 5, 94, 72, MENU_COL_BG, ps_menu_hero_colour(hero));
    if (hero == HERO_ARCHER) ps_menu_draw_archer_portrait(x, y);
    else if (hero == HERO_MAGE) ps_menu_draw_mage_portrait(x, y);
    else ps_menu_draw_warrior_portrait(x, y);
}

static void ps_menu_button_badge(int16_t x, int16_t y, const char* key, const char* text, uint8_t colour) {
    LCD_Draw_Rect(x, y, 36, 18, colour, 1);
    LCD_Draw_Rect(x + 2, y + 2, 32, 14, MENU_COL_BG, 1);
    ps_menu_bold_text(key, x + 6, y + 5, MENU_COL_TEXT, 1);
    LCD_printString(text, x + 42, y + 5, MENU_COL_TEXT, 1);
}

static void ps_menu_draw_title_bar(const char* title, const char* subtitle) {
    (void)subtitle;

    /* Single title bar: easier to read on the 240x240 screen. */
    LCD_Draw_Rect(8, 8, 224, 36, MENU_COL_BROWN, 1);
    LCD_Draw_Rect(12, 12, 216, 28, MENU_COL_BG, 1);
    LCD_Draw_Rect(12, 12, 216, 28, MENU_COL_YELLOW, 0);

    if (title[0] == 'P') {
        ps_menu_bold_text(title, 38, 17, MENU_COL_YELLOW, 2);
    } else {
        ps_menu_bold_text(title, 44, 17, MENU_COL_YELLOW, 2);
    }
}


static void ps_menu_mode_card(int16_t x, int16_t y, const char* title, const char* line, uint8_t selected, uint8_t colour) {
    uint8_t fill = selected ? MENU_COL_GREY : MENU_COL_BG;
    ps_menu_fill_panel(x, y, 202, 50, fill, colour);
    if (selected) {
        LCD_Draw_Rect(x - 2, y - 2, 206, 54, MENU_COL_TEXT, 0);
        ps_menu_bold_text(title, x + 18, y + 11, colour, 2);
    } else {
        LCD_printString(title, x + 18, y + 15, colour, 2);
    }
    LCD_printString(line, x + 18, y + 35, MENU_COL_TEXT, 1);
}


static void render_mode_select(PixelSiegeContext* ctx) {
    uint8_t battle_selected = (ctx->mode_selection == MODE_BATTLE);
    uint8_t tutorial_selected = !battle_selected;

    LCD_Fill_Buffer(MENU_COL_BG);
    ps_menu_draw_title_bar("PIXEL SIEGE", "");
    ps_menu_mode_card(19, 67, "BATTLE", "CHOOSE HERO AND FIGHT", battle_selected, MENU_COL_ORANGE);
    ps_menu_mode_card(19, 129, "TUTORIAL", "LEARN MOVE SKILL HEAL", tutorial_selected, MENU_COL_YELLOW);
    ps_menu_button_badge(24, 204, "BT1", "CONFIRM", MENU_COL_GREEN);
    ps_menu_button_badge(132, 204, "JOY", "SWITCH", MENU_COL_TEAL);
    LCD_Refresh(&cfg0);
}


/* ---------- tutorial flow helpers ---------- */
#ifndef TUT_COL_PANEL
#define TUT_COL_PANEL           15
#endif
#ifndef TUT_COL_TEXT
#define TUT_COL_TEXT            1
#endif
#ifndef TUT_COL_BORDER
#define TUT_COL_BORDER          11
#endif
#ifndef TUT_COL_SKILL
#define TUT_COL_SKILL           11
#endif
#ifndef TUT_COL_HEAL
#define TUT_COL_HEAL            3
#endif
#ifndef TUT_COL_ENEMY
#define TUT_COL_ENEMY           2
#endif

typedef enum {
    TUT_STEP_MOVE = 0,
    TUT_STEP_PAUSE_TO_SKILL = 1,
    TUT_STEP_SKILL = 2,
    TUT_STEP_PAUSE_TO_HEAL = 3,
    TUT_STEP_HEAL = 4,
    TUT_STEP_PAUSE_TO_DONE = 5,
    TUT_STEP_DONE = 6,
    TUT_STEP_FADE = 7
} TutorialStepFlow;

static PixelSiegeContext ps_tut_ctx;
static TutorialStepFlow ps_tut_step = TUT_STEP_MOVE;
static uint8_t ps_tut_inited = 0U;
static uint8_t ps_tut_targets_alive = 2U;
static uint8_t ps_tut_return_to_mode_select = 0U;
static uint8_t ps_tut_done_released = 0U;
static int16_t ps_tut_start_x = 0;
static uint32_t ps_tut_pause_until_tick = 0U;
static uint32_t ps_tut_flash_until_tick = 0U;

static void ps_tutorial_reset(void) {
    PixelSiegeContext empty_ctx = {0};
    ps_tut_ctx = empty_ctx;
    ps_tut_step = TUT_STEP_MOVE;
    ps_tut_inited = 0U;
    ps_tut_targets_alive = 2U;
    ps_tut_return_to_mode_select = 0U;
    ps_tut_done_released = 0U;
    ps_tut_start_x = 0;
    ps_tut_pause_until_tick = 0U;
    ps_tut_flash_until_tick = 0U;
}

static uint8_t ps_tutorial_should_exit(void) {
    return ps_tut_return_to_mode_select;
}

static void ps_tutorial_ensure(void) {
    if (!ps_tut_inited) {
        PixelSiegeContext empty_ctx = {0};
        ps_tut_ctx = empty_ctx;
        ps_tut_ctx.selected_hero = HERO_ARCHER;
        ps_setup_battle(&ps_tut_ctx);
        ps_tut_ctx.selected_hero = HERO_ARCHER;
        ps_tut_start_x = ps_tut_ctx.player.x;
        ps_tut_step = TUT_STEP_MOVE;
        ps_tut_targets_alive = 2U;
        ps_tut_return_to_mode_select = 0U;
        ps_tut_done_released = 0U;
        ps_tut_pause_until_tick = 0U;
        ps_tut_flash_until_tick = 0U;
        ps_tut_inited = 1U;
    }
}

static void ps_tutorial_bold_text(const char* s, int16_t x, int16_t y, uint8_t colour, uint8_t size) {
    LCD_printString(s, x, y, colour, size);
    LCD_printString(s, x + 1, y, colour, size);
}

static void ps_tutorial_banner(const char* title, const char* line, uint8_t colour) {
    (void)colour;

    /* Warm yellow tutorial-only banner:
       14=Brown outer shade, 11=Orange body, 5=Yellow inner title stripe, 1=White text.
       No purple/green per-step title colours, so the final banner stays simple. */
    LCD_Draw_Rect(8, 8, 224, 48, 14, 1);
    LCD_Draw_Rect(11, 11, 218, 42, 11, 1);
    LCD_Draw_Rect(14, 14, 212, 36, 14, 0);
    LCD_Draw_Rect(18, 17, 102, 20, 5, 1);

    ps_tutorial_bold_text(title, 23, 20, 1, 2);
    LCD_printString(line, 22, 40, 1, 1);
}


static void ps_tutorial_draw_archer(void) {
    /* Use the real selected-hero player sprite so tutorial hero matches the protagonist. */
    ps_tut_ctx.selected_hero = HERO_ARCHER;
    ps_draw_player_sprite(&ps_tut_ctx, TUT_COL_SKILL);
}


static void ps_tutorial_target_minion(int16_t x, int16_t y, uint8_t alive) {
    if (!alive) return;
    LCD_Draw_Rect(x + 3, y + 0, 8, 6, TUT_COL_ENEMY, 1);
    LCD_Draw_Rect(x + 1, y + 6, 12, 12, TUT_COL_ENEMY, 1);
    LCD_Draw_Rect(x + 3, y + 18, 3, 5, TUT_COL_ENEMY, 1);
    LCD_Draw_Rect(x + 9, y + 18, 3, 5, TUT_COL_ENEMY, 1);
    LCD_Draw_Rect(x + 6, y + 4, 2, 2, TUT_COL_TEXT, 1);
}

static void ps_tutorial_skill_flash(void) {
    uint32_t now = HAL_GetTick();
    int16_t sx;
    int16_t y;
    if (now >= ps_tut_flash_until_tick) return;
    /* Keep the heal step visually calm; the arrow prompt is only used for skill input. */
    if (ps_tut_step != TUT_STEP_PAUSE_TO_HEAL && ps_tut_step != TUT_STEP_SKILL) return;

    ps_render_attack_effect(&ps_tut_ctx);

    sx = ps_world_to_screen_x(&ps_tut_ctx, ps_tut_ctx.player.x);
    y = ps_tut_ctx.player.y + 12;
    if (sx < 12) sx = 12;
    if (sx > 92) sx = 92;

    /* Archer tutorial skill: two chunky forward arrows toward the minions. */
    LCD_Draw_Rect(sx + 24, y - 7, 82, 5, TUT_COL_SKILL, 1);
    LCD_Draw_Rect(sx + 100, y - 12, 8, 15, TUT_COL_SKILL, 1);
    LCD_Draw_Rect(sx + 94, y - 9, 8, 9, TUT_COL_TEXT, 1);

    LCD_Draw_Rect(sx + 18, y + 9, 94, 5, TUT_COL_SKILL, 1);
    LCD_Draw_Rect(sx + 106, y + 4, 8, 15, TUT_COL_SKILL, 1);
    LCD_Draw_Rect(sx + 100, y + 7, 8, 9, TUT_COL_TEXT, 1);
}


static void ps_tutorial_heal_flash(void) {
    uint32_t now = HAL_GetTick();
    int16_t sx = ps_world_to_screen_x(&ps_tut_ctx, ps_tut_ctx.player.x);
    int16_t y = ps_tut_ctx.player.y;
    if (now >= ps_tut_flash_until_tick) return;
    if (sx < 12) sx = 12;
    if (sx > 92) sx = 92;
    LCD_Draw_Rect(sx + 10, y - 18, 5, 18, TUT_COL_HEAL, 1);
    LCD_Draw_Rect(sx + 4, y - 12, 18, 5, TUT_COL_HEAL, 1);
    LCD_Draw_Rect(sx + 13, y - 26, 4, 10, TUT_COL_TEXT, 1);
    LCD_Draw_Rect(sx + 9, y - 22, 12, 4, TUT_COL_TEXT, 1);
}

static void ps_tutorial_update(void) {
    uint32_t now = HAL_GetTick();

    update_battle(&ps_tut_ctx);

    if (ps_tut_step == TUT_STEP_MOVE) {
        if ((ps_tut_ctx.player.x > (int16_t)(ps_tut_start_x + 4)) ||
            (ps_tut_ctx.player.x < (int16_t)(ps_tut_start_x - 4))) {
            ps_tut_step = TUT_STEP_PAUSE_TO_SKILL;
            ps_tut_pause_until_tick = now + 1000U;
            ps_tut_targets_alive = 0U;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_PAUSE_TO_SKILL) {
        if (now >= ps_tut_pause_until_tick) {
            ps_tut_step = TUT_STEP_SKILL;
            ps_tut_targets_alive = 2U;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_SKILL) {
        if (current_input.btn3_pressed) {
            ps_tut_targets_alive = 0U;
            ps_tut_flash_until_tick = now + 650U;
            ps_tut_step = TUT_STEP_PAUSE_TO_HEAL;
            ps_tut_pause_until_tick = now + 1000U;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_PAUSE_TO_HEAL) {
        if (now >= ps_tut_pause_until_tick) {
            ps_tut_step = TUT_STEP_HEAL;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_HEAL) {
        if (current_input.btn2_pressed) {
            ps_tut_flash_until_tick = now + 850U;
            ps_tut_step = TUT_STEP_PAUSE_TO_DONE;
            ps_tut_pause_until_tick = now + 700U;
            ps_tut_done_released = 0U;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_PAUSE_TO_DONE) {
        if (now >= ps_tut_pause_until_tick) {
            ps_tut_step = TUT_STEP_DONE;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_DONE) {
        if (!(current_input.btn2_pressed || current_input.btn3_pressed)) {
            ps_tut_done_released = 1U;
        } else if (ps_tut_done_released) {
            ps_tut_step = TUT_STEP_FADE;
            ps_tut_pause_until_tick = now + 650U;
        }
        return;
    }

    if (ps_tut_step == TUT_STEP_FADE) {
        if (now >= ps_tut_pause_until_tick) {
            ps_tut_return_to_mode_select = 1U;
        }
        return;
    }
}


static void ps_tutorial_render(void) {
    ps_tutorial_ensure();
    ps_tutorial_update();

    ps_render_world_background(&ps_tut_ctx);
    ps_tutorial_draw_archer();

    if (ps_tut_step == TUT_STEP_SKILL || ps_tut_step == TUT_STEP_PAUSE_TO_HEAL) {
        ps_tutorial_target_minion(150, 143, ps_tut_targets_alive >= 1U);
        ps_tutorial_target_minion(178, 143, ps_tut_targets_alive >= 2U);
    }

    ps_tutorial_skill_flash();
    ps_tutorial_heal_flash();

    if (ps_tut_step == TUT_STEP_MOVE) {
        ps_tutorial_banner("TUTORIAL", "MOVE LEFT OR RIGHT", TUT_COL_TEXT);
    } else if (ps_tut_step == TUT_STEP_SKILL) {
        ps_tutorial_banner("USE SKILL", "PRESS BT3 TO CLEAR MINIONS", TUT_COL_SKILL);
    } else if (ps_tut_step == TUT_STEP_HEAL) {
        ps_tutorial_banner("USE HEAL", "PRESS BT2 TO RECOVER", TUT_COL_HEAL);
    } else if (ps_tut_step == TUT_STEP_DONE) {
        ps_tutorial_banner("GOOD LUCK", "NOW FACE YOUR ECHOES", TUT_COL_TEXT);
    } else if (ps_tut_step == TUT_STEP_FADE) {
        /* Simple grey transition before returning to main menu. */
        LCD_Draw_Rect(0, 0, 240, 240, 15, 1);
        LCD_Draw_Rect(18, 88, 204, 48, 0, 1);
        LCD_Draw_Rect(22, 92, 196, 40, 15, 1);
        LCD_Draw_Rect(22, 92, 196, 40, 1, 0);
        ps_tutorial_bold_text("RETURNING", 50, 100, 1, 2);
        LCD_printString("BACK TO MAIN MENU", 50, 121, 1, 1);
    }

    LCD_Refresh(&cfg0);
}


static void render_tutorial(void) {
    ps_tutorial_render();
}


static void render_hero_select(PixelSiegeContext* ctx) {
    HeroType selected = ctx->selected_hero;
    uint8_t c = ps_menu_hero_colour(selected);

    LCD_Fill_Buffer(MENU_COL_BG);
    ps_menu_draw_title_bar("SELECT HERO", "");
    ps_menu_fill_panel(10, 54, 96, 132, MENU_COL_BG, MENU_COL_GREY);

    if (selected == HERO_ARCHER) {
        LCD_Draw_Rect(15, 63, 86, 30, MENU_COL_GREY, 1);
        LCD_Draw_Rect(15, 63, 86, 30, MENU_COL_ORANGE, 0);
        ps_menu_bold_text("ARCHER", 23, 70, MENU_COL_ORANGE, 2);
    } else {
        LCD_printString("ARCHER", 24, 73, MENU_COL_ORANGE, 1);
    }

    if (selected == HERO_MAGE) {
        LCD_Draw_Rect(15, 101, 86, 30, MENU_COL_GREY, 1);
        LCD_Draw_Rect(15, 101, 86, 30, MENU_COL_TEAL, 0);
        ps_menu_bold_text("MAGE", 27, 108, MENU_COL_TEAL, 2);
    } else {
        LCD_printString("MAGE", 28, 111, MENU_COL_TEAL, 1);
    }

    if (selected == HERO_WARRIOR) {
        LCD_Draw_Rect(15, 139, 86, 30, MENU_COL_GREY, 1);
        LCD_Draw_Rect(15, 139, 86, 30, MENU_COL_YELLOW, 0);
        ps_menu_bold_text("WARRIOR", 20, 146, MENU_COL_YELLOW, 2);
    } else {
        LCD_printString("WARRIOR", 23, 149, MENU_COL_YELLOW, 1);
    }

    ps_menu_draw_hero_portrait(selected, 132, 58);
    ps_menu_bold_text(ps_menu_hero_title(selected), 128, 136, c, 2);
    LCD_printString(ps_menu_hero_role(selected), 130, 156, MENU_COL_TEXT, 1);
    ps_menu_stat_line("HP",    124, 174, ps_menu_hero_hp(selected),    MENU_COL_GREEN);
    ps_menu_stat_line("ATK",   124, 188, ps_menu_hero_atk(selected),   MENU_COL_ORANGE);
    ps_menu_stat_line("RANGE", 124, 202, ps_menu_hero_range(selected), MENU_COL_TEAL);
    ps_menu_stat_line("MANA",  124, 216, ps_menu_hero_mana(selected),  MENU_COL_PURPLE);
    ps_menu_button_badge(14, 205, "BT1", "START", MENU_COL_GREEN);
    ps_menu_button_badge(14, 225, "JOY", "PICK", MENU_COL_TEAL);
    LCD_Refresh(&cfg0);
}


/* Warrior skill uses a larger crescent so it reads differently from a normal attack. */
static void ps_render_warrior_skill_crescent(const PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    uint32_t age;
    int16_t sx;
    int16_t base_y;
    int16_t cx;
    int16_t cy;
    int16_t reach;

    if (ctx->selected_hero != HERO_WARRIOR) return;
    if (ctx->last_player_skill_tick == 0U) return;

    age = now - ctx->last_player_skill_tick;
    if (age > 420U) return;
    if (!ps_visible_world_x(ctx, ctx->player.x, 72)) return;

    sx = ps_world_to_screen_x(ctx, ctx->player.x);
    base_y = ctx->player.y + 10;
    reach = 30 + (int16_t)(age / 24U);
    cx = sx + reach;
    cy = base_y - 2;

    /* White-gold forward crescent made from arc-like line segments, not a filled circle. */
    LCD_Draw_Line(cx - 22, cy + 16, cx - 8,  cy + 10, COL_TEXT);
    LCD_Draw_Line(cx - 8,  cy + 10, cx + 8,  cy - 2,  COL_TEXT);
    LCD_Draw_Line(cx + 8,  cy - 2,  cx + 16, cy - 18, COL_TEXT);

    LCD_Draw_Line(cx - 20, cy + 18, cx - 6,  cy + 12, COL_TOWER);
    LCD_Draw_Line(cx - 6,  cy + 12, cx + 10, cy - 1,  COL_TOWER);
    LCD_Draw_Line(cx + 10, cy - 1,  cx + 19, cy - 16, COL_TOWER);

    LCD_Draw_Line(cx - 17, cy + 13, cx - 3,  cy + 7,  COL_ORANGE);
    LCD_Draw_Line(cx - 3,  cy + 7,  cx + 9,  cy - 5,  COL_ORANGE);

    ps_fill_box(cx + 16, cy - 20, 7, 7, COL_TEXT);
    ps_fill_box(cx + 20, cy - 15, 5, 5, COL_TOWER);
    ps_fill_box(cx - 25, cy + 13, 6, 5, COL_TOWER);
}

static void render_battle(PixelSiegeContext* ctx) {
    char top_line[32];
    char stage_line[32];
    uint32_t now = HAL_GetTick();

    LCD_Fill_Buffer(0);

    if (ctx->player_dead) {
        uint32_t remain_ms = (now >= ctx->respawn_until_tick) ? 0U : (ctx->respawn_until_tick - now);
        sprintf(top_line, "DEAD %lus L%d", (unsigned long)((remain_ms + 999U) / 1000U), ctx->player_level);
    } else {
        sprintf(top_line, "P:%d/%d L%d E%d", ctx->player.hp, ctx->player.max_hp, ctx->player_level, ctx->player_exp);
    }
    LCD_printString(top_line, 6, 10, COL_PLAYER, 1);

    snprintf(stage_line, sizeof(stage_line), "%s", ps_stage_name(ctx->stage));
    LCD_printString(stage_line, 96, 10, COL_TEXT, 1);

    ps_render_world_background(ctx);
    ps_draw_fountain(ctx);

    /* The friendly crystal is no longer drawn in the final gameplay layout. */

    if (ctx->friend_tower.alive) {
        uint8_t c = (now < ctx->friend_tower.hit_flash_until_tick) ? COL_HIT_FLASH : COL_PLAYER;
        ps_draw_tower_sprite(ctx, &ctx->friend_tower, c);
        if (ps_visible_world_x(ctx, ctx->friend_tower.x, 24)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->friend_tower.x);
            ps_draw_hp_bar(sx, ctx->friend_tower.y - 8, 24,
                           ctx->friend_tower.hp, ctx->friend_tower.max_hp, COL_TEXT, COL_PLAYER);
        }
    }

    ps_render_speed_boost_effect(ctx);
    ps_render_player_heal_effect(ctx);

    if (!ctx->player_dead) {
        if (now < ctx->player_hit_flash_until_tick) {
            ps_draw_player_sprite(ctx, COL_HIT_FLASH);
        } else {
            ps_draw_player_sprite(ctx, COL_PLAYER);
        }

        ps_render_recall_effect(ctx);

        if (ps_visible_world_x(ctx, ctx->player.x, 20)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->player.x);
            ps_draw_hp_bar(sx, ctx->player.y - 8, 22,
                           ctx->player.hp, ctx->player.max_hp, COL_TEXT, COL_PLAYER);
        }
    }

    ps_render_range_hint(ctx);
    render_minions(ctx);
    ps_render_objective_marker(ctx);

    if (ctx->mini_boss_1.alive) {
        uint8_t c = (now < ctx->mini_boss_1.hit_flash_until_tick) ? COL_HIT_FLASH : COL_ENEMY;
        ps_draw_boss_sprite(ctx, &ctx->mini_boss_1, c, 0);
        if (ps_visible_world_x(ctx, ctx->mini_boss_1.x, 20)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->mini_boss_1.x);
            ps_draw_hp_bar(sx, ctx->mini_boss_1.y - 8, 22,
                           ctx->mini_boss_1.hp, ctx->mini_boss_1.max_hp, COL_TEXT, COL_ENEMY);
        }
    }

    if (ctx->mini_boss_2.alive) {
        uint8_t c = (now < ctx->mini_boss_2.hit_flash_until_tick) ? COL_HIT_FLASH : COL_ENEMY;
        ps_draw_boss_sprite(ctx, &ctx->mini_boss_2, c, 0);
        if (ps_visible_world_x(ctx, ctx->mini_boss_2.x, 20)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->mini_boss_2.x);
            ps_draw_hp_bar(sx, ctx->mini_boss_2.y - 8, 22,
                           ctx->mini_boss_2.hp, ctx->mini_boss_2.max_hp, COL_TEXT, COL_ENEMY);
        }
    }

    if (ctx->tower.alive) {
        uint8_t c = (now < ctx->tower.hit_flash_until_tick) ? COL_HIT_FLASH : COL_TOWER;
        ps_draw_tower_sprite(ctx, &ctx->tower, c);
        if (ps_visible_world_x(ctx, ctx->tower.x, 24)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->tower.x);
            ps_draw_hp_bar(sx, ctx->tower.y - 8, 24,
                           ctx->tower.hp, ctx->tower.max_hp, COL_TEXT, COL_TOWER);
        }

        if (ctx->stage == STAGE_MINI_BOSSES && ps_visible_world_x(ctx, ctx->tower.x, 26)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->tower.x);
            LCD_printString("LOCK", sx - 2, ctx->tower.y + 40, COL_TEXT, 1);
        }
    }

    if (ctx->final_boss.alive) {
        uint8_t c = (now < ctx->final_boss.hit_flash_until_tick) ? COL_HIT_FLASH : COL_ENEMY;
        ps_draw_boss_sprite(ctx, &ctx->final_boss, c, 1);
        if (ps_visible_world_x(ctx, ctx->final_boss.x, 24)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->final_boss.x);
            ps_draw_hp_bar(sx, ctx->final_boss.y - 8, 28,
                           ctx->final_boss.hp, ctx->final_boss.max_hp, COL_TEXT, COL_ENEMY);
        }
    }

    if (ctx->crystal.alive) {
        uint8_t c = (now < ctx->crystal.hit_flash_until_tick) ? COL_HIT_FLASH : COL_MAGE;
        ps_draw_crystal_sprite(ctx, &ctx->crystal, c);
        if (ps_visible_world_x(ctx, ctx->crystal.x, 24)) {
            int16_t sx = ps_world_to_screen_x(ctx, ctx->crystal.x);
            ps_draw_hp_bar(sx, ctx->crystal.y - 8, 24,
                           ctx->crystal.hp, ctx->crystal.max_hp, COL_TEXT, COL_MAGE);
        }
    }

    {
        int i;
        for (i = 0; i < MAX_ENEMY_PROJECTILES; i++) {
            if (ctx->projectiles[i].active && ps_visible_world_x(ctx, ctx->projectiles[i].x, 8)) {
                int16_t sx = ps_world_to_screen_x(ctx, ctx->projectiles[i].x);
                LCD_printString("o", sx, ctx->projectiles[i].y, ctx->projectiles[i].colour, 2);
            }
        }
    }

    ps_render_projectiles(ctx);
    ps_render_attack_effect(ctx);
    ps_render_warrior_skill_crescent(ctx);
    render_feedback(ctx);
    ps_render_skill_icon(ctx);
    ps_render_heal_icon(ctx);


    if (ctx->player_dead) {
        /* Soft defeat overlay: dim the battle without hiding the last scene completely. */
        uint32_t remain_ms = (now >= ctx->respawn_until_tick) ? 0U : (ctx->respawn_until_tick - now);
        char respawn_line[20];
        int16_t dx;
        int16_t dy;
        sprintf(respawn_line, "REVIVE %lus", (unsigned long)((remain_ms + 999U) / 1000U));

        for (dy = BATTLEFIELD_Y; dy < HUD_BOTTOM_Y; dy += 4) {
            for (dx = ((dy / 4) & 1) ? 2 : 0; dx < SCREEN_W; dx += 4) {
                ps_fill_box(dx, dy, 2, 2, 0U);
            }
        }

        ps_fill_box(47, 58, 146, 58, 0U);
        ps_fill_box(50, 61, 140, 52, 15U);
        ps_fill_box(54, 65, 132, 44, 10U);
        ps_fill_box(60, 71, 120, 5, 13U);
        LCD_printString("RESTING", 78, 80, COL_TEXT, 2);
        LCD_printString(respawn_line, 68, 99, COL_TEXT, 1);
    } else if (now < ctx->level_flash_until_tick) {
        LCD_printString("LEVEL UP", 64, 48, COL_GOOD, 2);
    }

    if (ctx->player_dead) {
        LCD_printString("WAIT TO RESPAWN", 42, 220, COL_TEXT, 1);
    } else if (ctx->recall_active) {
        LCD_printString("RECALLING", 62, 220, COL_WATER, 1);
    } else if (now < ctx->recall_speed_boost_until_tick) {
        LCD_printString("SPEED UP", 68, 220, COL_WATER, 1);
    } else {
        LCD_printString("BT2 HEAL", 144, 200, COL_GOOD, 2);
        LCD_printString("BT3 SKILL", 144, 218, COL_MAGE, 2);
    }
    LCD_Refresh(&cfg0);
}

static void render_result(PixelSiegeContext* ctx) {
    uint32_t now = HAL_GetTick();
    uint8_t pulse = ((now / 360U) % 2U) ? COL_TOWER : COL_TEAL;
    uint8_t dim = ((now / 520U) % 2U) ? COL_GREY : COL_PURPLE;

    LCD_Fill_Buffer(0);


    LCD_Draw_Rect(8, 8, 224, 224, COL_BROWN, 0);
    LCD_Draw_Rect(12, 12, 216, 216, COL_GREY, 0);
    LCD_Draw_Rect(16, 16, 208, 208, COL_PURPLE, 0);

    if (ctx->player_won) {
        /* crown emblem */
        LCD_Draw_Rect(91, 24, 58, 20, COL_TOWER, 1);
        LCD_Draw_Rect(96, 17, 9, 14, COL_TOWER, 1);
        LCD_Draw_Rect(116, 12, 9, 19, COL_TOWER, 1);
        LCD_Draw_Rect(136, 17, 9, 14, COL_TOWER, 1);
        LCD_Draw_Rect(99, 35, 42, 6, COL_TEAL, 1);
        LCD_Draw_Rect(102, 26, 5, 5, COL_TEXT, 1);
        LCD_Draw_Rect(118, 21, 5, 5, COL_TEXT, 1);
        LCD_Draw_Rect(134, 26, 5, 5, COL_TEXT, 1);

        LCD_Draw_Rect(28, 52, 184, 34, COL_TEAL, 1);
        LCD_Draw_Rect(32, 56, 176, 26, 0, 1);
        LCD_Draw_Rect(32, 56, 176, 26, COL_TOWER, 0);
        LCD_printString("VICTORY", 56, 61, COL_TOWER, 3);

        LCD_Draw_Rect(28, 100, 184, 70, COL_GREY, 1);
        LCD_Draw_Rect(32, 104, 176, 62, 0, 1);
        LCD_Draw_Rect(32, 104, 176, 62, COL_TEAL, 0);
        LCD_printString("YOU DEFEATED", 48, 112, COL_TEXT, 2);
        LCD_printString("THE ONE", 78, 132, pulse, 2);
        LCD_printString("WITHIN.", 82, 151, COL_TOWER, 2);

        LCD_Draw_Rect(54, 180, 132, 2, COL_TEAL, 1);
        LCD_Draw_Rect(76, 186, 88, 2, COL_TOWER, 1);
    } else {
        LCD_Draw_Rect(22, 24, 196, 34, COL_PURPLE, 1);
        LCD_Draw_Rect(26, 28, 188, 26, 0, 1);
        LCD_Draw_Rect(26, 28, 188, 26, COL_GREY, 0);
        LCD_printString("YOU FELL...", 28, 35, COL_TOWER, 3);

        /* inverted sword planted into the ground */
        LCD_Draw_Rect(117, 70, 7, 49, COL_GREY, 1);
        LCD_Draw_Rect(119, 75, 3, 38, COL_TEXT, 1);
        LCD_Draw_Rect(104, 69, 33, 5, COL_TOWER, 1);
        LCD_Draw_Rect(112, 60, 17, 10, COL_BROWN, 1);
        LCD_Draw_Rect(116, 55, 9, 7, COL_TOWER, 1);
        LCD_Draw_Line(112, 119, 120, 132, COL_GREY);
        LCD_Draw_Line(128, 119, 120, 132, COL_GREY);
        LCD_Draw_Rect(71, 132, 98, 4, COL_BROWN, 1);
        LCD_Draw_Rect(87, 137, 67, 3, dim, 1);

        LCD_Draw_Rect(28, 145, 184, 42, COL_GREY, 1);
        LCD_Draw_Rect(32, 149, 176, 34, 0, 1);
        LCD_Draw_Rect(32, 149, 176, 34, COL_PURPLE, 0);
        LCD_printString("WILL YOU", 66, 154, COL_TEXT, 2);
        LCD_printString("RISE AGAIN?", 48, 172, pulse, 2);
    }

    LCD_Draw_Rect(22, 198, 88, 26, COL_TEAL, 1);
    LCD_Draw_Rect(26, 202, 80, 18, 0, 1);
    LCD_printString("BT2", 34, 205, COL_GREY, 1);
    LCD_printString("RETRY", 62, 205, COL_TEXT, 1);

    LCD_Draw_Rect(130, 198, 88, 26, COL_TOWER, 1);
    LCD_Draw_Rect(134, 202, 80, 18, 0, 1);
    LCD_printString("BT3", 142, 205, COL_GREY, 1);
    LCD_printString("MENU", 172, 205, COL_TEXT, 1);

    LCD_Refresh(&cfg0);
}

/* ---------- respawn ---------- */

static uint32_t ps_respawn_ms(const PixelSiegeContext* ctx) {
    switch (ctx->player_level) {
        case 4: return PLAYER_RESPAWN_L4_MS;
        case 3: return PLAYER_RESPAWN_L3_MS;
        case 2: return PLAYER_RESPAWN_L2_MS;
        case 1:
        default: return PLAYER_RESPAWN_L1_MS;
    }
}

static void ps_start_respawn(PixelSiegeContext* ctx, uint32_t now) {
    if (ctx->player_dead) return;

    ctx->player_dead = 1;
    ctx->player.hp = 0;
    ctx->recall_active = 0;
    ctx->respawn_until_tick = now + ps_respawn_ms(ctx);
    ctx->player_freeze_until_tick = 0;
    ctx->player_slow_until_tick = 0;
    ps_set_feedback(ctx, "RESPAWN", COL_ENEMY, 0);
    ps_lose_beep();
}

static void ps_finish_respawn(PixelSiegeContext* ctx, uint32_t now) {
    ctx->player_dead = 0;
    ctx->player.x = PLAYER_MIN_X;
    ctx->player.y = PLAYER_Y_POS;
    ctx->player.hp = ctx->player.max_hp;
    ctx->player_hit_flash_until_tick = now + PLAYER_REVIVE_FLASH_MS;
    ctx->recall_speed_boost_until_tick = now + PLAYER_REVIVE_BOOST_MS;
    ctx->respawn_until_tick = 0;
    ctx->fountain_flash_until_tick = now + 500U;
    ps_set_feedback(ctx, "REVIVE", COL_GOOD, 0);
    ps_confirm_beep();
    ps_update_camera(ctx);
}

/* ---------- update ---------- */

static void update_mode_select(PixelSiegeContext* ctx) {
    Direction current_direction = joystick_data.direction;

    if ((current_direction == S && ctx->last_direction != S) ||
        (current_direction == N && ctx->last_direction != N)) {
        ctx->mode_selection = (ctx->mode_selection == MODE_BATTLE) ? MODE_TUTORIAL : MODE_BATTLE;
    }

    ctx->last_direction = current_direction;

    if (current_input.btn3_pressed) {
        ps_confirm_beep();
        ps_enter_state(ctx, (ctx->mode_selection == MODE_BATTLE) ? PS_HERO_SELECT : PS_TUTORIAL);
    }

    if (current_input.btn2_pressed) {
        ps_back_beep();
        ps_enter_state(ctx, PS_WELCOME);
    }
}

static void update_hero_select(PixelSiegeContext* ctx) {
    Direction current_direction = joystick_data.direction;

    if (current_direction == S && ctx->last_direction != S) {
        ctx->selected_hero = (ctx->selected_hero == HERO_WARRIOR) ? HERO_ARCHER : (HeroType)(ctx->selected_hero + 1);
    } else if (current_direction == N && ctx->last_direction != N) {
        ctx->selected_hero = (ctx->selected_hero == HERO_ARCHER) ? HERO_WARRIOR : (HeroType)(ctx->selected_hero - 1);
    }

    ctx->last_direction = current_direction;

    if (current_input.btn3_pressed) {
        ps_confirm_beep();
        ps_setup_battle(ctx);
        ps_enter_state(ctx, PS_BATTLE);
    }

    if (current_input.btn2_pressed) {
        ps_back_beep();
        ps_enter_state(ctx, PS_MODE_SELECT);
    }
}

static void update_battle(PixelSiegeContext* ctx) {
    Direction current_direction = joystick_data.direction;
    uint32_t now = HAL_GetTick();
    int16_t move_speed;

    if (ctx->player_dead) {
        if (now >= ctx->respawn_until_tick) {
            ps_finish_respawn(ctx, now);
        } else {
            move_speed = 0;
        }
    }

    if (now < ctx->player_freeze_until_tick) {
        move_speed = 0;
    } else if (now < ctx->recall_speed_boost_until_tick) {
        move_speed = RECALL_BOOST_SPEED;
    } else if (now < ctx->player_slow_until_tick) {
        move_speed = PLAYER_SLOW_SPEED;
    } else {
        move_speed = RECALL_NORMAL_SPEED;
    }

    if (!ctx->player_dead) {
        ps_update_recall_button(ctx, now);
        ps_update_recall(ctx, now);

        if (!ctx->recall_active) {
            if (current_direction == S && ctx->player.x < PLAYER_MAX_X) {
                ctx->player.x += move_speed;
            } else if (current_direction == N && ctx->player.x > PLAYER_MIN_X) {
                ctx->player.x -= move_speed;
            }

            if (current_input.btn2_pressed) ps_handle_player_heal(ctx, now);
            if (current_input.btn3_pressed) ps_handle_player_skill(ctx, now);

            ps_handle_player_auto_attack(ctx, now);
        }
    }

    ps_try_spawn_minions(ctx, now);
    ps_update_player_minions(ctx, now);
    ps_update_enemy_minions(ctx, now);
    ps_try_spawn_enemy_projectile(ctx, now);
    ps_update_projectiles(ctx, now);
    ps_update_fountain(ctx, now);
    ps_update_stage_progress(ctx);
    ps_update_camera(ctx);

    if (ctx->stage == STAGE_COMPLETE) {
        ctx->player_won = 1;
        ps_win_beep();
        ps_enter_state(ctx, PS_RESULT);
        return;
    }

    if (!ctx->friend_tower.alive) {
        ctx->player_won = 0;
        ps_lose_beep();
        ps_enter_state(ctx, PS_RESULT);
        return;
    }

    if (!ctx->player_dead && ctx->player.hp == 0) {
        ps_start_respawn(ctx, now);
        return;
    }
}

/* ---------- main ---------- */

MenuState Game3_Run(void) {
    PixelSiegeContext ctx;

    ctx.state = PS_WELCOME;
    ctx.mode_selection = MODE_BATTLE;
    ctx.selected_hero = HERO_ARCHER;
    ctx.stage = STAGE_MINI_BOSSES;
    ctx.last_direction = CENTRE;
    ctx.state_tick = HAL_GetTick();
    ctx.last_player_spawn_tick = 0;
    ctx.last_enemy_spawn_tick = 0;
    ctx.last_player_attack_tick = 0;
    ctx.last_player_skill_tick = 0;
    ctx.last_player_heal_tick = 0;
    ctx.player_heal_effect_until_tick = 0;
    ctx.player_skill_active_until_tick = 0;
    ctx.player_hit_flash_until_tick = 0;
    ctx.player_freeze_until_tick = 0;
    ctx.player_slow_until_tick = 0;
    ctx.last_fountain_heal_tick = 0;
    ctx.fountain_flash_until_tick = 0;
    ctx.recall_start_tick = 0;
    ctx.recall_speed_boost_until_tick = 0;
    ctx.recall_button_last_tick = 0;
    ctx.recall_active = 0;
    ctx.recall_button_was_pressed = 0;
    ctx.player_level = 1;
    ctx.player_exp = 0;
    ctx.level_flash_until_tick = 0;
    ctx.player_dead = 0;
    ctx.respawn_until_tick = 0;
    ctx.player_won = 0;
    ctx.combo_hits = 0;
    ctx.camera_x = 0;
    ps_reset_projectiles(&ctx);

    ps_init_recall_button();
    ps_init_sevenseg();
    PWM_SetDuty(&pwm_cfg, 50);
    ps_startup_beep();

    while (ctx.state != PS_EXIT) {
        uint32_t frame_start = HAL_GetTick();

        Input_Read();
        Joystick_Read(&joystick_cfg, &joystick_data);

        switch (ctx.state) {
            case PS_WELCOME:
                if (current_input.btn3_pressed) {
                    ps_confirm_beep();
                    ps_enter_state(&ctx, PS_MODE_SELECT);
                } else if (current_input.btn2_pressed) {
                    ps_back_beep();
                    ps_enter_state(&ctx, PS_EXIT);
                }
                render_welcome();
                break;

            case PS_MODE_SELECT:
                update_mode_select(&ctx);
                render_mode_select(&ctx);
                break;

            case PS_TUTORIAL:
                render_tutorial();
                if (ps_tutorial_should_exit()) {
                    ps_tutorial_reset();
                    ctx.state = PS_WELCOME;
                }
                break;

            case PS_HERO_SELECT:
                update_hero_select(&ctx);
                render_hero_select(&ctx);
                break;

            case PS_BATTLE:
                update_battle(&ctx);
                render_battle(&ctx);
                break;

            case PS_RESULT:
                if (current_input.btn3_pressed) {
                    ps_confirm_beep();
                    ps_enter_state(&ctx, PS_EXIT);
                } else if (current_input.btn2_pressed) {
                    ps_confirm_beep();
                    ps_setup_battle(&ctx);
                    ps_enter_state(&ctx, PS_BATTLE);
                }
                render_result(&ctx);
                break;

            case PS_EXIT:
            default:
                break;
        }

        ps_update_sevenseg(&ctx, HAL_GetTick());

        {
            uint32_t frame_time = HAL_GetTick() - frame_start;
            if (frame_time < GAME3_FRAME_TIME_MS) {
                HAL_Delay(GAME3_FRAME_TIME_MS - frame_time);
            }
        }
    }

    PWM_SetDuty(&pwm_cfg, 50);
    buzzer_off(&buzzer_cfg);
    return MENU_STATE_HOME;
}
