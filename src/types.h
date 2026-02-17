#pragma once

#include <Arduino.h>
#include "config.h"

// =============================================================================
// ENUMS & STRUCTS
// =============================================================================

enum GameScreen {
    TITLE_SCREEN,
    GAME_PLAYING,
    GAME_OVER,
    EXTRAS_MENU,
    CREDITS_SCREEN,
    SPECIAL_DEATH_ANIMATION,
    HATS_MENU,
    DEATH_FREEZE
};

struct GameState {
    int score = 0;
    int highScore = 0;
    int dinoY = GROUND_LEVEL - DINO_HEIGHT;
    int dinoVelocity = 0;
    bool isJumping = false;
    bool gameOver = false;
    bool invincible = false;
    float obstacleSpeed = 4.0;
    int maxObstacles = 1;
    int activeObstacles = 1;
    int currentMinGap = OBS_MIN_GAP;

    bool jumpHeld = false;
    bool jumpBuffered = false;
    unsigned long jumpStartTime = 0;
    unsigned long jumpBufferTime = 0;
    unsigned long dinoLandedTime = 0;

    bool invincibilityAvailable = false;
    bool invincibilityUsed = false;
    bool allowGaugeProgress = false;
    int nextInvincibilityLevel = INVINCIBILITY_LEVEL_INCREMENT;
    unsigned long invincibilityStartTime = 0;
    int gaugeProgress = 0;

    int currentFrame = 0;
    unsigned long lastFrameTime = 0;

    GameScreen currentScreen = TITLE_SCREEN;
    int menuSelection = 0;

    unsigned long specialDeathStartTime = 0;
    unsigned long deathFreezeStartTime = 0;

    // Hat system
    int tokens = 0;
    uint8_t ownedHats = 0;       // bitmask: bit 0 = hat 0, etc.
    int8_t equippedHat = -1;     // -1 = none, 0-4 = hat index
    int hatMenuSelection = 0;
    int tokensEarnedThisRun = 0;
    bool bonusAwarded = false;

    // Head start system
    uint8_t ownedHeadStarts = 0;   // bitmask: bit 0 = lvl 25, bit 1 = lvl 50
    int8_t equippedHeadStart = -1; // -1 = none, 0 = lvl 25, 1 = lvl 50
    int extrasSelection = 0;       // cursor in extras menu
};

struct Obstacles {
    float x[MAX_OBSTACLES];
    int topY[MAX_OBSTACLES];
};