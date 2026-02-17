#pragma once

// =============================================================================
// HARDWARE CONFIG
// =============================================================================
#define BUTTON_PIN          1   // A button = Jump / Select
#define INVINCIBILITY_PIN   5   // B button = Invincibility / Back
#define UP_PIN              2   // UP button = Menu navigate up
#define DOWN_PIN            3   // DOWN button = Menu navigate down
#define OPTIONS_PIN         46  // OPTIONS button = Hold to reset in Extras

#define SCR_W  320
#define SCR_H  170

// =============================================================================
// COLORS (RGB565)
// =============================================================================
#define COL_BG        0x0000
#define COL_WHITE     0xFFFF
#define COL_GROUND    0xC618
#define COL_OBSTACLE  0xFFFF
#define COL_OBS_TOP   0xFFFF
#define COL_OBS_DARK  0xC618
#define COL_PLAYER    0xFFFF
#define COL_PLAYER2   0xFFFF
#define COL_SCORE     0xFFE0
#define COL_GAUGE_BG  0x4208
#define COL_GAUGE_FG  0x07E0
#define COL_INVINCIBLE 0xFFE0
#define COL_TITLE     0x07FF
#define COL_MENU_SEL  0xFFE0
#define COL_GRAY      0x8410

// Hat colors
#define COL_HAT_CAP     0xF800  // Red
#define COL_HAT_TOPHAT  0xC618  // Silver
#define COL_HAT_CROWN   0xFFE0  // Gold
#define COL_HAT_WIZARD  0x780F  // Purple
#define COL_HAT_HALO    0xFFE0  // Gold

// =============================================================================
// GAME CONFIG
// =============================================================================
#define GROUND_Y        160
#define GROUND_LEVEL    (GROUND_Y - 2)

#define DINO_START_X    30
#define DINO_PIXEL_SCALE 3
#define DINO_WIDTH      (10 * DINO_PIXEL_SCALE)
#define DINO_HEIGHT     (15 * DINO_PIXEL_SCALE)

#define DINO_JUMP_POWER 16
#define GRAVITY         2
#define MAX_JUMP_DURATION 400

#define MAX_OBSTACLES   5
#define OBS_WIDTH       20
#define OBS_MIN_HEIGHT  40
#define OBS_MAX_HEIGHT  110
#define OBS_MIN_GAP     60   // Minimum pixel gap between obstacles
#define OBS_CLOSE_THRESHOLD 120  // If gap < this, cap the shorter one's height
#define OBS_CLOSE_MAX_HEIGHT 90  // Max height for an obstacle near a tall neighbor

#define INVINCIBILITY_LEVEL_INCREMENT 25
#define INVINCIBILITY_DURATION 3000

#define FRAME_INTERVAL       33
#define FRAME_SWITCH_INTERVAL 150
#define JUMP_GRACE_PERIOD    100
#define BUFFER_TIME_WINDOW   200
#define SPECIAL_DEATH_DELAY  3000
#define DEATH_FREEZE_DELAY   1000  // Show where player died before game over

#define SPECIAL_PATTERN_WIDTH  24
#define SPECIAL_PATTERN_HEIGHT 11
#define SPECIAL_PATTERN_SCALE  3

// Visual offset to lower the player sprite without affecting hitbox
#define DINO_VISUAL_OFFSET  10

// =============================================================================
// HAT CONFIG
// =============================================================================
#define NUM_HATS        5
#define TOKENS_PER_AWARD 10

// Head start config
#define NUM_HEAD_STARTS    2
#define HEAD_START_PRICE_1 50    // Level 25
#define HEAD_START_PRICE_2 100   // Level 50