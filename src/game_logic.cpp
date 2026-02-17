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
        gs.gaugeProgress = 100;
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
            gs.nextInvincibilityLevel, 0, 100);
    } else if (gs.allowGaugeProgress && gs.invincibilityUsed) {
        int since = gs.score - gs.nextInvincibilityLevel;
        if (since >= 0 && since <= INVINCIBILITY_LEVEL_INCREMENT) {
            gs.gaugeProgress = map(since, 0, INVINCIBILITY_LEVEL_INCREMENT, 0, 100);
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
        // Fast-fall: if falling and button released, apply extra gravity
        if (gs.dinoVelocity > 0 && !btnHeld) {
            gs.dinoVelocity += GRAVITY * 2;
        } else {
            gs.dinoVelocity += GRAVITY;
        }
    }

    gs.dinoY += gs.dinoVelocity;

    if (gs.dinoY > dinoGround) {
        gs.dinoY = dinoGround;
        gs.dinoVelocity = 0;
        gs.isJumping = false;
        gs.dinoLandedTime = millis();
    }
}

// =============================================================================
// SMART OBSTACLE SPAWNING
//
// 1. Find a spawn X that keeps at least OBS_MIN_GAP from all other obstacles
// 2. If the nearest neighbor is close and tall, cap this obstacle's height
//    so the player can realistically jump both
// =============================================================================

static void spawnObstacle(int idx) {
    // Find the rightmost obstacle (excluding this one) to space from
    float rightmostX = 0;
    for (int j = 0; j < gs.activeObstacles; j++) {
        if (j == idx) continue;
        if (obs.x[j] > rightmostX) rightmostX = obs.x[j];
    }

    // Ensure minimum gap from the rightmost obstacle
    float minSpawnX = rightmostX + OBS_WIDTH + gs.currentMinGap;
    if (minSpawnX < SCR_W) minSpawnX = SCR_W;

    obs.x[idx] = random((int)minSpawnX, (int)minSpawnX + 120);

    // Find the nearest neighbor and its distance
    float nearestDist = 9999;
    int nearestHeight = 0;
    for (int j = 0; j < gs.activeObstacles; j++) {
        if (j == idx) continue;
        float dist = obs.x[idx] - obs.x[j];
        if (dist < 0) dist = -dist;
        if (dist < nearestDist) {
            nearestDist = dist;
            nearestHeight = GROUND_Y - obs.topY[j];
        }
    }

    // If neighbor is close and tall, cap this obstacle's height
    // (only applies when min gap is active)
    int maxH = OBS_MAX_HEIGHT;
    if (gs.currentMinGap > 0 && nearestDist < OBS_CLOSE_THRESHOLD && nearestHeight > OBS_CLOSE_MAX_HEIGHT) {
        maxH = OBS_CLOSE_MAX_HEIGHT;
    }

    int minTopY = GROUND_Y - maxH;
    int maxTopY = GROUND_Y - OBS_MIN_HEIGHT;
    obs.topY[idx] = random(minTopY, maxTopY);
}

void updateObstacles() {
    updateSpeedAndCount();

    for (int i = 0; i < gs.activeObstacles; i++) {
        obs.x[i] -= gs.obstacleSpeed;

        if (obs.x[i] < -OBS_WIDTH) {
            if (i < gs.maxObstacles) {
                spawnObstacle(i);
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
    // 14 difficulty tiers — gentle ramp to 25, then brutal spike
    if (gs.score >= 100) {
        gs.maxObstacles = 5; gs.obstacleSpeed = 11.0; gs.currentMinGap = 0;
        if (!gs.bonusAwarded) {
            gs.tokens += 50;
            gs.tokensEarnedThisRun += 50;
            gs.bonusAwarded = true;
            saveHatData();
        }
    } else if (gs.score >= 85) {
        gs.maxObstacles = 5; gs.obstacleSpeed = 10.5; gs.currentMinGap = 0;
    } else if (gs.score >= 70) {
        gs.maxObstacles = 5; gs.obstacleSpeed = 10.0; gs.currentMinGap = 0;
    } else if (gs.score >= 60) {
        gs.maxObstacles = 5; gs.obstacleSpeed = 9.5;  gs.currentMinGap = 0;
    } else if (gs.score >= 50) {
        gs.maxObstacles = 4; gs.obstacleSpeed = 9.0;  gs.currentMinGap = 0;
    } else if (gs.score >= 40) {
        gs.maxObstacles = 4; gs.obstacleSpeed = 8.5;  gs.currentMinGap = 0;
    } else if (gs.score >= 35) {
        gs.maxObstacles = 3; gs.obstacleSpeed = 8.0;  gs.currentMinGap = 0;
    } else if (gs.score >= 30) {
        gs.maxObstacles = 3; gs.obstacleSpeed = 7.5;  gs.currentMinGap = 0;
    } else if (gs.score >= 25) {
        // === SPIKE ===
        gs.maxObstacles = 3; gs.obstacleSpeed = 7.0;  gs.currentMinGap = 0;
    } else if (gs.score >= 20) {
        gs.maxObstacles = 2; gs.obstacleSpeed = 5.5;  gs.currentMinGap = OBS_MIN_GAP;
    } else if (gs.score >= 15) {
        gs.maxObstacles = 1; gs.obstacleSpeed = 5.2;  gs.currentMinGap = OBS_MIN_GAP;
    } else if (gs.score >= 10) {
        gs.maxObstacles = 1; gs.obstacleSpeed = 5.0;  gs.currentMinGap = OBS_MIN_GAP;
    } else if (gs.score >= 5) {
        gs.maxObstacles = 1; gs.obstacleSpeed = 4.7;  gs.currentMinGap = OBS_MIN_GAP;
    } else {
        gs.maxObstacles = 1; gs.obstacleSpeed = 4.5;  gs.currentMinGap = OBS_MIN_GAP;
    }

    if (gs.activeObstacles < gs.maxObstacles) {
        gs.activeObstacles = gs.maxObstacles;
    }
}

void checkCollisions() {
    if (gs.invincible) return;

    // Hitbox uses visual position (with DINO_VISUAL_OFFSET) so collision
    // matches what the player sees on screen
    // Small centered hitbox — very forgiving
    int hbW = 10;
    int hbH = 12;
    int hbX = DINO_START_X + (DINO_WIDTH - hbW) / 2;
    int hbY = gs.dinoY + DINO_VISUAL_OFFSET + (DINO_HEIGHT - hbH) / 2;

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

                // Award tokens for obstacles cleared
                int obstacleTokens = gs.score / TOKENS_PER_AWARD;
                gs.tokensEarnedThisRun += obstacleTokens;
                gs.tokens += obstacleTokens;
                saveHatData();

                // Go to freeze frame first — let player see where they died
                gs.currentScreen = DEATH_FREEZE;
                gs.deathFreezeStartTime = millis();
                return;
            }
        }
    }
}