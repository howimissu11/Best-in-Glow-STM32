#ifndef GAME_2_H
#define GAME_2_H

#include "Menu.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Game 2: Cave Gem Collection
 *
 * Main integration point:
 *   - main.c calls Game2_Run() when MENU_STATE_GAME_2 is selected.
 *   - Game2_Run() returns MENU_STATE_HOME when the player leaves Game 2.
 *   - Game2_Run() returns MENU_STATE_GAME_3 when all four gem types have
 *     been collected and the player confirms entering Game 3.
 */
MenuState Game2_Run(void);

/* Gem catalogue used by Game 2. */
typedef enum {
    GAME2_GEM_RED = 0,
    GAME2_GEM_BLUE,
    GAME2_GEM_GREEN,
    GAME2_GEM_DIAMOND,
    GAME2_GEM_TYPE_COUNT
} Game2GemType;

/*
 * Cross-level reward flags.
 * Game 3 can include Game_2.h and call these functions to check whether
 * Game 2 unlocked the enhanced weapon.
 */
extern uint8_t g_game2_enhanced_weapon_unlocked;

uint8_t Game2_IsEnhancedWeaponUnlocked(void);
uint8_t Game2_GetBossDamageMultiplier(void);
uint8_t Game2_GetEnhancedAttackRangeBonus(void);
uint8_t Game2_GetEnhancedAttackFrequencyBonus(void);

/* User-visible timing constants for the new Game 2 mechanics. */
#define GAME2_SHIELD_LONGPRESS_MS      2000U
#define GAME2_SHIELD_DURATION_MS       3000U
#define GAME2_SHIELD_COOLDOWN_MS       10000U
#define GAME2_PAUSE_SETTLEMENT_HOLD_MS 3000U

/*
 * BT4 is used to open/close the gem encyclopedia.
 * Game_2.c reads BT4 directly on PC4, active low.
 * Configure PC4 as GPIO input with pull-up, pressed = low.
 */

#ifdef __cplusplus
}
#endif

#endif /* GAME_2_H */
