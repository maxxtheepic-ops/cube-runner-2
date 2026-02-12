#include "game_state.h"

// =============================================================================
// GLOBAL DEFINITIONS
// =============================================================================

TFT_eSPI tft = TFT_eSPI();
Preferences prefs;

GameState gs;
Obstacles obs;
unsigned long previousMillis = 0;

bool jumpPressed = false;
bool menuPressed = false;
bool upPressed = false;
bool downPressed = false;
bool lastJumpState = HIGH;
bool lastMenuState = HIGH;
bool lastUpState = HIGH;
bool lastDownState = HIGH;

// Dirty tracking
bool screenNeedsFullDraw = true;
int lastMenuSelection = -1;

int lastDrawnScore = -1;
int lastDrawnGaugeProgress = -1;
bool lastDrawnInvincible = false;
bool lastDrawnInvincibilityDot = false;

int prevDinoY = -1;
int prevDinoFrame = -1;
int8_t prevEquippedHat = -1;

int prevObsX[MAX_OBSTACLES];
int prevObsTopY[MAX_OBSTACLES];
int prevActiveObs = 0;

int lastRainbowIdx = -1;
bool specialPromptDrawn = false;

// =============================================================================
// PERSISTENCE
// =============================================================================

void loadHighScore() {
    prefs.begin("cuberunner", true);
    gs.highScore = prefs.getInt("highscore", 0);
    prefs.end();
    Serial.printf("Loaded high score: %d\n", gs.highScore);
}

void saveHighScore() {
    prefs.begin("cuberunner", false);
    prefs.putInt("highscore", gs.highScore);
    prefs.end();
    Serial.printf("Saved high score: %d\n", gs.highScore);
}

void loadHatData() {

    prefs.begin("cuberunner", true);
    gs.tokens = prefs.getInt("tokens", 0);
    gs.ownedHats = prefs.getUChar("ownedHats", 0);
    gs.equippedHat = prefs.getChar("equippedHat", -1);
    prefs.end();
    Serial.printf("Loaded hat data: tokens=%d owned=0x%02X equipped=%d\n",
                  gs.tokens, gs.ownedHats, gs.equippedHat);
}

void saveHatData() {
    prefs.begin("cuberunner", false);
    prefs.putInt("tokens", gs.tokens);
    prefs.putUChar("ownedHats", gs.ownedHats);
    prefs.putChar("equippedHat", gs.equippedHat);
    prefs.end();
}

// =============================================================================
// GAME RESET
// =============================================================================

void resetGame() {
    gs.score = 0;
    gs.dinoY = GROUND_LEVEL - DINO_HEIGHT;
    gs.dinoVelocity = 0;
    gs.isJumping = false;
    gs.gameOver = false;
    gs.obstacleSpeed = 5.0;
    gs.maxObstacles = 1;
    gs.activeObstacles = 1;

    gs.invincible = false;
    gs.invincibilityAvailable = false;
    gs.invincibilityUsed = false;
    gs.allowGaugeProgress = false;
    gs.nextInvincibilityLevel = INVINCIBILITY_LEVEL_INCREMENT;
    gs.invincibilityStartTime = 0;
    gs.gaugeProgress = 0;
    gs.currentFrame = 0;

    lastDrawnScore = -1;
    lastDrawnGaugeProgress = -1;
    lastDrawnInvincible = false;
    lastDrawnInvincibilityDot = false;
    prevDinoY = -1;
    prevDinoFrame = -1;
    prevEquippedHat = gs.equippedHat;
    prevActiveObs = 0;
    screenNeedsFullDraw = true;

    gs.tokensEarnedThisRun = 0;

    for (int i = 0; i < MAX_OBSTACLES; i++) {
        obs.x[i] = random(SCR_W, SCR_W + 150);
        obs.topY[i] = random(GROUND_Y - OBS_MAX_HEIGHT, GROUND_Y - OBS_MIN_HEIGHT);
        prevObsX[i] = -100;
        prevObsTopY[i] = 0;
    }
}