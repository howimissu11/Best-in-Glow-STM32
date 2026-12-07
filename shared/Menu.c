#include "Menu.h"
#include "LCD.h"
#include "InputHandler.h"
#include "Joystick.h"
#include "stm32l4xx_hal.h"
#include <stdio.h>

extern ST7789V2_cfg_t cfg0;          // LCD configuration from main.c
extern Joystick_cfg_t joystick_cfg;  // Joystick configuration
extern Joystick_t joystick_data;     // Current joystick readings

// Menu options
static const char* menu_options[] = {
    "MAZE RUN",
    "GEM HUNT",
    "LAST ECHO"
};
#define NUM_MENU_OPTIONS 3

// Frame rate for menu (in milliseconds)
#define MENU_FRAME_TIME_MS 30  // ~33 FPS

/**
 * @brief Render the home menu screen
 */
/* ---------- MOBA_PATCH_V9_HOME_MENU_SELECT_FIX_BEGIN ---------- */
static void ps_home_fill_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t colour) {
    LCD_Draw_Rect(x, y, w, h, colour, 1);
}

static void ps_home_outline_box(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t colour) {
    LCD_Draw_Rect(x, y, w, h, colour, 0);
}

static void ps_home_draw_icon_maze_v9(uint16_t x, uint16_t y, uint8_t selected) {
    uint8_t wall = selected ? 1 : 11;
    uint8_t dot = selected ? 5 : 5;

    // Maze walls. Do not draw a large black filled circle here; it looked like a blob.
    ps_home_outline_box(x + 4, y + 3, 34, 24, wall);
    ps_home_fill_box(x + 8,  y + 7, 18, 4, wall);
    ps_home_fill_box(x + 8,  y + 15, 4, 10, wall);
    ps_home_fill_box(x + 18, y + 15, 16, 4, wall);
    ps_home_fill_box(x + 30, y + 8, 4, 11, wall);
    ps_home_fill_box(x + 24, y + 23, 10, 4, wall);

    // Small runner / exit spark.
    LCD_Draw_Circle(x + 14, y + 21, 3, dot, 1);
    ps_home_fill_box(x + 40, y + 12, 4, 4, dot);
}

static void ps_home_draw_icon_gem_v9(uint16_t x, uint16_t y, uint8_t selected) {
    uint8_t top = selected ? 1 : 13;
    uint8_t mid = selected ? 13 : 13;
    uint8_t low = selected ? 5 : 6;
    uint8_t shine = selected ? 5 : 1;

    ps_home_fill_box(x + 13, y + 0, 18, 6, top);
    ps_home_fill_box(x + 8,  y + 6, 28, 8, mid);
    ps_home_fill_box(x + 13, y + 14, 18, 8, low);
    ps_home_fill_box(x + 18, y + 22, 8, 8, 4);
    ps_home_fill_box(x + 17, y + 6, 4, 18, shine);
    ps_home_fill_box(x + 27, y + 6, 4, 18, shine);
}

static void ps_home_draw_icon_echo_v9(uint16_t x, uint16_t y, uint8_t selected) {
    uint8_t shell = selected ? 1 : 12;
    uint8_t ring = selected ? 5 : 15;
    uint8_t core = selected ? 6 : 5;

    ps_home_fill_box(x + 6,  y + 5, 34, 22, shell);
    ps_home_fill_box(x + 10, y + 9, 26, 14, 0);
    LCD_Draw_Circle(x + 23, y + 16, 9, ring, 1);
    LCD_Draw_Circle(x + 23, y + 16, 4, core, 1);
    ps_home_fill_box(x + 2,  y + 11, 8, 10, 14);
    ps_home_fill_box(x + 36, y + 11, 8, 10, 14);
}

static void ps_home_draw_icon_v9(uint8_t index, uint16_t x, uint16_t y, uint8_t selected) {
    if (index == 0U) {
        ps_home_draw_icon_maze_v9(x, y, selected);
    } else if (index == 1U) {
        ps_home_draw_icon_gem_v9(x, y, selected);
    } else {
        ps_home_draw_icon_echo_v9(x, y, selected);
    }
}

static uint8_t ps_home_option_colour_v9(uint8_t index, uint8_t selected) {
    if (selected) return 1;
    if (index == 0U) return 11;
    if (index == 1U) return 13;
    return 5;
}

static void ps_home_draw_title_v9(void) {
    // Split title into two lines so it never runs off the 240 px display.
    ps_home_fill_box(8, 6, 224, 56, 14);
    ps_home_fill_box(12, 10, 216, 48, 0);
    ps_home_outline_box(12, 10, 216, 48, 5);
    ps_home_outline_box(16, 14, 208, 40, 15);

    LCD_printString("BEST IN", 57, 16, 5, 3);
    LCD_printString("GLOW", 84, 40, 11, 2);
}

static void ps_home_draw_option_card_v9(uint8_t index, uint8_t selected) {
    uint16_t y = (uint16_t)(70U + ((uint16_t)index * 43U));
    uint8_t pulse = (uint8_t)((HAL_GetTick() / 260U) & 1U);
    uint8_t border = selected ? (pulse ? 5 : 6) : 15;
    uint8_t inner = selected ? 14 : 0;
    uint8_t text_colour = ps_home_option_colour_v9(index, selected);

    ps_home_fill_box(14, y, 212, 36, border);
    ps_home_fill_box(18, y + 4, 204, 28, inner);

    if (selected) {
        ps_home_outline_box(12, y - 2, 216, 40, 1);
        LCD_printString(">", 24, y + 10, 1, 2);
        LCD_printString("PLAY", 178, y + 22, 1, 1);
    }

    ps_home_draw_icon_v9(index, 38, y + 4, selected);
    LCD_printString((char*)menu_options[index], 86, y + 10, text_colour, 2);
}

static void ps_home_draw_full_v9(MenuSystem* menu) {
    LCD_Fill_Buffer(0);

    // Background stars / pixels.
    ps_home_fill_box(4, 20, 3, 3, 15);
    ps_home_fill_box(232, 28, 3, 3, 15);
    ps_home_fill_box(24, 213, 3, 3, 5);
    ps_home_fill_box(214, 210, 3, 3, 13);

    ps_home_draw_title_v9();

    for (uint8_t i = 0; i < NUM_MENU_OPTIONS; i++) {
        ps_home_draw_option_card_v9(i, (uint8_t)(i == menu->selected_option));
    }

    LCD_printString("UP/DOWN", 40, 216, 15, 1);
    LCD_printString("BT3 START", 130, 216, 1, 1);
}
/* ---------- MOBA_PATCH_V9_HOME_MENU_SELECT_FIX_END ---------- */

static void render_home_menu(MenuSystem* menu) {
    ps_home_draw_full_v9(menu);
    LCD_Refresh(&cfg0);
}

// ==============================================
// PUBLIC API IMPLEMENTATION
// ==============================================

void Menu_Init(MenuSystem* menu) {
    menu->selected_option = 0;
}

MenuState Menu_Run(MenuSystem* menu) {
    static Direction last_direction = CENTRE;      // Track last direction for debouncing
    MenuState selected_game = MENU_STATE_HOME;     // Which game was selected

    // Menu's own loop - runs until game is selected
    while (1) {
        uint32_t frame_start = HAL_GetTick();

        // Read input
        Input_Read();

        // Read current joystick position
        Joystick_Read(&joystick_cfg, &joystick_data);

        // Handle joystick navigation (up/down to select option)
        Direction current_direction = joystick_data.direction;

        if (current_direction == S && last_direction != S) {  // Joystick pushed DOWN
            menu->selected_option++;
            if (menu->selected_option >= NUM_MENU_OPTIONS) {
                menu->selected_option = 0;  // Wrap around
            }
        }
        else if (current_direction == N && last_direction != N) {  // Joystick pushed UP
            if (menu->selected_option == 0) {
                menu->selected_option = NUM_MENU_OPTIONS - 1;  // Wrap around
            } else {
                menu->selected_option--;
            }
        }

        last_direction = current_direction;

        // Handle button press to select current option
        if (current_input.btn3_pressed) {
            if (menu->selected_option == 0) {
                selected_game = MENU_STATE_GAME_1;
            } else if (menu->selected_option == 1) {
                selected_game = MENU_STATE_GAME_2;
            } else if (menu->selected_option == 2) {
                selected_game = MENU_STATE_GAME_3;
            }
            break;  // Exit menu loop - game selected!
        }

        // Render menu
        render_home_menu(menu);

        // Frame timing - wait for remainder of frame time
        uint32_t frame_time = HAL_GetTick() - frame_start;
        if (frame_time < MENU_FRAME_TIME_MS) {
            HAL_Delay(MENU_FRAME_TIME_MS - frame_time);
        }
    }

    return selected_game;  // Return which game was selected
}
