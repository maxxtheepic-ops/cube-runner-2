#include "game_logic.h"
#include "game_state.h"
#include "config.h"

// =============================================================================
// GAME LOGIC
// =============================================================================

void handleGameLogic() {
    updateInvincibility();
    handleJump();
    applyPhysics();
    updateObstacles();
    checkCollisions();

    if (millis() - gs.lastFrameTime > FRAME_SWITCH_INTERVAL) {
        gs.currentFrame = (gs.currentFrame + 1) % 4;
        gs.lastFrameTime = millis();
    }
}

void updateInvincibility() {
    if (gs.score >= gs.nextInvincibilityLevel && !gs.invincibilityUsed) {
        gs.invincibilityAvailable = true;
        gs.gaugeProgress = 5;
    }

    if (gs.invincibilityAvailable && digitalRead(INVINCIBILITY_PIN) == LOW) {
        gs.invincible = true;
        gs.invincibilityStartTime = millis();
        gs.invincibilityAvailable = false;
        gs.invincibilityUsed = true;
        gs.allowGaugeProgress = true;
        gs.gaugeProgress = 0;
    }

    if (gs.invincibilityStartTime != 0 &&
        millis() - gs.invincibilityStartTime >= INVINCIBILITY_DURATION) {
        gs.invincible = false;
        gs.invincibilityStartTime = 0;
    }

    if (gs.score < gs.nextInvincibilityLevel) {
        gs.gaugeProgress = map(gs.score,
            gs.nextInvincibilityLevel - INVINCIBILITY_LEVEL_INCREMENT,
            gs.nextInvincibilityLevel, 0, 5);
    } else if (gs.allowGaugeProgress && gs.invincibilityUsed) {
        int since = gs.score - gs.nextInvincibilityLevel;
        if (since >= 0 && since <= INVINCIBILITY_LEVEL_INCREMENT) {
            gs.gaugeProgress = map(since, 0, INVINCIBILITY_LEVEL_INCREMENT, 0, 5);
        }
        if (since >= INVINCIBILITY_LEVEL_INCREMENT) {
            gs.invincibilityUsed = false;
            gs.allowGaugeProgress = false;
            gs.nextInvincibilityLevel += INVINCIBILITY_LEVEL_INCREMENT;
            gs.gaugeProgress = 0;
        }
    }
}

void handleJump() {
    int dinoGround = GROUND_LEVEL - DINO_HEIGHT;

    if (jumpPressed) {
        if (gs.dinoY >= dinoGround ||
            (millis() - gs.dinoLandedTime <= JUMP_GRACE_PERIOD)) {
            gs.isJumping = true;
            gs.jumpStartTime = millis();
            gs.jumpHeld = true;
            gs.dinoVelocity = -DINO_JUMP_POWER;
        } else {
            gs.jumpBuffered = true;
            gs.jumpBufferTime = millis();
        }
    }

    if (gs.dinoY >= dinoGround && gs.jumpBuffered &&
        (millis() - gs.jumpBufferTime <= BUFFER_TIME_WINDOW)) {
        gs.isJumping = true;
        gs.jumpStartTime = millis();
        gs.jumpHeld = true;
        gs.dinoVelocity = -DINO_JUMP_POWER;
        gs.jumpBuffered = false;
    }
}

void applyPhysics() {
    bool btnHeld = (digitalRead(BUTTON_PIN) == LOW);
    int dinoGround = GROUND_LEVEL - DINO_HEIGHT;

    if (gs.isJumping && gs.jumpHeld) {
        unsigned long dur = millis() - gs.jumpStartTime;
        if (btnHeld && dur < MAX_JUMP_DURATION) {
            gs.dinoVelocity = -DINO_JUMP_POWER + (dur / 50);
        } else {
            gs.jumpHeld = false;
        }
    }

    if (!gs.jumpHeld) {
        gs.dinoVelocity += GRAVITY;
    }

    gs.dinoY += gs.dinoVelocity;

    if (gs.dinoY > dinoGround) {
        gs.dinoY = dinoGround;
        gs.dinoVelocity = 0;
        gs.isJumping = false;
        gs.dinoLandedTime = millis();
    }
}

void updateObstacles() {
    updateSpeedAndCount();

    for (int i = 0; i < gs.activeObstacles; i++) {
        obs.x[i] -= gs.obstacleSpeed;

        if (obs.x[i] < -OBS_WIDTH) {
            if (i < gs.maxObstacles) {
                obs.x[i] = random(SCR_W, SCR_W + 150);
                obs.topY[i] = random(GROUND_Y - OBS_MAX_HEIGHT, GROUND_Y - OBS_MIN_HEIGHT);
            } else {
                obs.x[i] = SCR_W + 200;
            }
            gs.score++;
        }
    }

    if (gs.activeObstacles > gs.maxObstacles) {
        gs.activeObstacles--;
    }
}

void updateSpeedAndCount() {
    if (gs.score >= 100) {
        gs.maxObstacles = 5; gs.obstacleSpeed = 9.0;
    } else if (gs.score >= 80) {
        gs.maxObstacles = 5; gs.obstacleSpeed = 8.0;
    } else if (gs.score >= 60) {
        gs.maxObstacles = 4; gs.obstacleSpeed = 7.5;
    } else if (gs.score >= 40) {
        gs.maxObstacles = 3; gs.obstacleSpeed = 6.5;
    } else if (gs.score >= 20) {
        gs.maxObstacles = 2; gs.obstacleSpeed = 6.0;
    } else if (gs.score >= 10) {
        gs.maxObstacles = 1; gs.obstacleSpeed = 5.5;
    }

    if (gs.activeObstacles < gs.maxObstacles) {
        gs.activeObstacles = gs.maxObstacles;
    }
}

void checkCollisions() {
    if (gs.invincible) return;

    int hbX = DINO_START_X + 6;
    int hbW = DINO_WIDTH - 12;
    int hbY = gs.dinoY + 6;
    int hbH = DINO_HEIGHT - 10;

    for (int i = 0; i < gs.maxObstacles; i++) {
        int ox = (int)obs.x[i];
        if (ox < SCR_W && ox + OBS_WIDTH > 0) {
            if (hbX < ox + OBS_WIDTH &&
                hbX + hbW > ox &&
                hbY + hbH > obs.topY[i] &&
                hbY < GROUND_Y) {

                gs.gameOver = true;
                if (gs.score > gs.highScore) {
                    gs.highScore = gs.score;
                    saveHighScore();
                }

                // Award tokens
                gs.tokensEarnedThisRun = gs.score / TOKENS_PER_AWARD;
                gs.tokens += gs.tokensEarnedThisRun;
                saveHatData();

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
        }
    }
}