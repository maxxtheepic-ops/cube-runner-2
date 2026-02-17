// =============================================================================
// CUBE RUNNER 2 - ESP32-S3 with ST7789 Color Display
// =============================================================================

#include <Arduino.h>
#include "config.h"
#include "types.h"
#include "hats.h"
#include "game_state.h"
#include "game_logic.h"
#include "drawing.h"

// =============================================================================
// SETUP
// =============================================================================

void setup() {
    Serial.begin(9600);
    delay(2000);

    Serial.println();
    Serial.println("================================");
    Serial.println("   CUBE RUNNER 2");
    Serial.println("   ESP32-S3 Color Edition");
    Serial.println("================================");

    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(INVINCIBILITY_PIN, INPUT_PULLUP);
    pinMode(UP_PIN, INPUT_PULLUP);
    pinMode(DOWN_PIN, INPUT_PULLUP);
    pinMode(OPTIONS_PIN, INPUT_PULLUP);

    Serial.println("Initializing display...");
    tft.init();
    tft.setRotation(3);
    // NOTE: For best performance, set SPI_FREQUENCY to 80000000 in your
    // TFT_eSPI User_Setup.h, or add to platformio.ini build_flags:
    //   build_flags = -DSPI_FREQUENCY=80000000
    // The ST7789 supports up to 80MHz. Default is often 27MHz.
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, LOW);

    Serial.printf("Screen: %d x %d\n", tft.width(), tft.height());
    tft.fillScreen(COL_BG);

    loadHighScore();
    loadHatData();
    randomSeed(analogRead(0));
    resetGame();
    Serial.println("Game ready!");
}

// =============================================================================
// MAIN LOOP
// =============================================================================

void loop() {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis < FRAME_INTERVAL) return;
    previousMillis = currentMillis;

    // Read all 4 buttons
    bool curJump = digitalRead(BUTTON_PIN);
    bool curMenu = digitalRead(INVINCIBILITY_PIN);
    bool curUp   = digitalRead(UP_PIN);
    bool curDown = digitalRead(DOWN_PIN);

    jumpPressed  = (lastJumpState == HIGH && curJump == LOW);
    menuPressed  = (lastMenuState == HIGH && curMenu == LOW);
    upPressed    = (lastUpState   == HIGH && curUp   == LOW);
    downPressed  = (lastDownState == HIGH && curDown == LOW);

    lastJumpState = curJump;
    lastMenuState = curMenu;
    lastUpState   = curUp;
    lastDownState = curDown;

    switch (gs.currentScreen) {

        // =================================================================
        // TITLE SCREEN (4 options: START, HATS, EXTRAS, CREDITS)
        // =================================================================
        case TITLE_SCREEN:
            if (downPressed) {
                gs.menuSelection = (gs.menuSelection + 1) % 4;
            }
            if (upPressed) {
                gs.menuSelection = (gs.menuSelection + 3) % 4;
            }
            if (jumpPressed) {
                switch (gs.menuSelection) {
                    case 0:  // START
                        resetGame();
                        gs.currentScreen = GAME_PLAYING;
                        screenNeedsFullDraw = true;
                        return;
                    case 1:  // HATS
                        gs.hatMenuSelection = 0;
                        gs.currentScreen = HATS_MENU;
                        screenNeedsFullDraw = true;
                        return;
                    case 2:  // EXTRAS
                        gs.extrasSelection = 0;
                        gs.currentScreen = EXTRAS_MENU;
                        screenNeedsFullDraw = true;
                        return;
                    case 3:  // CREDITS
                        gs.currentScreen = CREDITS_SCREEN;
                        screenNeedsFullDraw = true;
                        return;
                }
            }
            drawTitleScreen();
            break;

        // =================================================================
        // GAME PLAYING
        // =================================================================
        case GAME_PLAYING:
            if (!gs.gameOver) {
                handleGameLogic();
            }
            if (gs.gameOver) {
                return;
            }
            drawGame();
            break;

        // =================================================================
        // DEATH FREEZE — hold the game screen so player sees where they died
        // =================================================================
        case DEATH_FREEZE:
            // Screen stays exactly as it was at moment of death — no redraw
            if (currentMillis - gs.deathFreezeStartTime >= DEATH_FREEZE_DELAY) {
                if (gs.score >= 100) {
                    gs.currentScreen = SPECIAL_DEATH_ANIMATION;
                    gs.specialDeathStartTime = millis();
                    screenNeedsFullDraw = true;
                    specialPromptDrawn = false;
                } else {
                    gs.currentScreen = GAME_OVER;
                    screenNeedsFullDraw = true;
                }
                return;
            }
            break;

        // =================================================================
        // SPECIAL DEATH ANIMATION
        // =================================================================
        case SPECIAL_DEATH_ANIMATION:
            drawSpecialDeathAnimation();
            if (currentMillis - gs.specialDeathStartTime >= SPECIAL_DEATH_DELAY) {
                if (jumpPressed || menuPressed || upPressed || downPressed) {
                    gs.currentScreen = GAME_OVER;
                    screenNeedsFullDraw = true;
                    return;
                }
            }
            break;

        // =================================================================
        // GAME OVER
        // =================================================================
        case GAME_OVER:
            if (jumpPressed) {
                gs.menuSelection = 0;
                gs.currentScreen = TITLE_SCREEN;
                screenNeedsFullDraw = true;
                lastMenuSelection = -1;
                return;
            }
            drawGameOver();
            break;

        // =================================================================
        // HATS MENU
        // =================================================================
        case HATS_MENU:
            if (downPressed) {
                gs.hatMenuSelection = (gs.hatMenuSelection + 1) % NUM_HATS;
            }
            if (upPressed) {
                gs.hatMenuSelection = (gs.hatMenuSelection + NUM_HATS - 1) % NUM_HATS;
            }
            if (jumpPressed) {
                int idx = gs.hatMenuSelection;
                bool owned = (gs.ownedHats & (1 << idx)) != 0;
                bool equipped = (gs.equippedHat == idx);

                if (equipped) {
                    // Unequip
                    gs.equippedHat = -1;
                    saveHatData();
                } else if (owned) {
                    // Equip
                    gs.equippedHat = idx;
                    saveHatData();
                } else if (gs.tokens >= hatDefs[idx].price) {
                    // Buy and auto-equip
                    gs.tokens -= hatDefs[idx].price;
                    gs.ownedHats |= (1 << idx);
                    gs.equippedHat = idx;
                    saveHatData();
                }
            }
            if (menuPressed) {
                gs.menuSelection = 0;
                gs.currentScreen = TITLE_SCREEN;
                screenNeedsFullDraw = true;
                lastMenuSelection = -1;
                return;
            }
            drawHatsMenu();
            break;

        // =================================================================
        // EXTRAS MENU (with head starts and hold-to-reset)
        // =================================================================
        case EXTRAS_MENU: {
            bool optionsHeld = (digitalRead(OPTIONS_PIN) == LOW);

            if (!resetComplete) {
                if (optionsHeld) {
                    if (resetHoldStart == 0) {
                        resetHoldStart = millis();
                    } else if (millis() - resetHoldStart >= 5000) {
                        resetAllData();
                        resetComplete = true;
                    }
                } else {
                    resetHoldStart = 0;
                }

                // Navigation
                if (downPressed) {
                    gs.extrasSelection = (gs.extrasSelection + 1) % 3;
                }
                if (upPressed) {
                    gs.extrasSelection = (gs.extrasSelection + 2) % 3;
                }

                // Select head start
                if (jumpPressed) {
                    int sel = gs.extrasSelection;
                    if (sel == 0) {
                        // None
                        gs.equippedHeadStart = -1;
                        saveHatData();
                    } else {
                        int hsIdx = sel - 1;  // 0 = lvl 25, 1 = lvl 50
                        int price = (hsIdx == 0) ? HEAD_START_PRICE_1 : HEAD_START_PRICE_2;
                        bool owned = (gs.ownedHeadStarts & (1 << hsIdx)) != 0;
                        bool equipped = (gs.equippedHeadStart == hsIdx);

                        if (equipped) {
                            // Unequip → back to None
                            gs.equippedHeadStart = -1;
                            saveHatData();
                        } else if (owned) {
                            // Equip
                            gs.equippedHeadStart = hsIdx;
                            saveHatData();
                        } else if (gs.tokens >= price) {
                            // Buy and equip
                            gs.tokens -= price;
                            gs.ownedHeadStarts |= (1 << hsIdx);
                            gs.equippedHeadStart = hsIdx;
                            saveHatData();
                        }
                    }
                }
            }

            if (menuPressed) {
                resetHoldStart = 0;
                resetComplete = false;
                gs.currentScreen = TITLE_SCREEN;
                screenNeedsFullDraw = true;
                lastMenuSelection = -1;
                return;
            }
            drawExtrasMenu();
            break;
        }

        // =================================================================
        // CREDITS
        // =================================================================
        case CREDITS_SCREEN:
            if (jumpPressed || menuPressed) {
                gs.currentScreen = TITLE_SCREEN;
                screenNeedsFullDraw = true;
                lastMenuSelection = -1;
                return;
            }
            drawCreditsScreen();
            break;
    }
}