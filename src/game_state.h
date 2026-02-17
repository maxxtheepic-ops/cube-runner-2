#pragma once

#include <TFT_eSPI.h>
#include <Preferences.h>
#include "types.h"
#include "config.h"

// =============================================================================
// GLOBALS (declared extern, defined in game_state.cpp)
// =============================================================================

extern TFT_eSPI tft;
extern Preferences prefs;

extern GameState gs;
extern Obstacles obs;
extern unsigned long previousMillis;

// Button state
extern bool jumpPressed;
extern bool menuPressed;
extern bool upPressed;
extern bool downPressed;
extern bool lastJumpState;
extern bool lastMenuState;
extern bool lastUpState;
extern bool lastDownState;

// Dirty tracking
extern bool screenNeedsFullDraw;
extern int lastMenuSelection;

extern int lastDrawnScore;
extern int lastDrawnGaugeProgress;
extern bool lastDrawnInvincible;
extern bool lastDrawnInvincibilityDot;

extern int prevDinoY;
extern int prevDinoFrame;
extern int8_t prevEquippedHat;

extern int prevObsX[MAX_OBSTACLES];
extern int prevObsTopY[MAX_OBSTACLES];
extern int prevActiveObs;

extern int lastRainbowIdx;
extern bool specialPromptDrawn;

// Extras menu reset tracking
extern unsigned long resetHoldStart;
extern bool resetComplete;

// =============================================================================
// FUNCTIONS
// =============================================================================

void resetGame();
void loadHighScore();
void saveHighScore();
void loadHatData();
void saveHatData();
void resetAllData();