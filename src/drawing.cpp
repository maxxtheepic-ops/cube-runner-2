#include "drawing.h"
#include "game_state.h"
#include "pixel_art.h"
#include "hats.h"
#include "config.h"

#define OBS_CAP_EXTEND 0
#define OBS_FULL_W     (OBS_WIDTH + OBS_CAP_EXTEND * 2)

// =============================================================================
// DRAWING - PIXEL ART (direct to tft)
// =============================================================================

void drawPixelArt(int baseX, int baseY, const uint8_t pixels[][2], int count, uint16_t color) {
    int s = DINO_PIXEL_SCALE;
    bool rainbow = gs.invincible;
    uint16_t rainbowCol = rainbow ? RAINBOW[(millis() / 100) % 7] : 0;
    for (int i = 0; i < count; i++) {
        int px = pixels[i][0];
        int py = pixels[i][1];
        int sx = baseX + px * s;
        int sy = baseY + (py - 4) * s;
        if (sx >= 0 && sx + s <= SCR_W && sy >= 0 && sy + s <= SCR_H) {
            uint16_t c = rainbow ? rainbowCol : ((py <= 7) ? COL_PLAYER2 : color);
            tft.fillRect(sx, sy, s, s, c);
        }
    }
}

void erasePixelArt(int baseX, int baseY, const uint8_t pixels[][2], int count) {
    int s = DINO_PIXEL_SCALE;
    for (int i = 0; i < count; i++) {
        int px = pixels[i][0];
        int py = pixels[i][1];
        int sx = baseX + px * s;
        int sy = baseY + (py - 4) * s;
        if (sx >= 0 && sx + s <= SCR_W && sy >= 0 && sy + s <= SCR_H) {
            tft.fillRect(sx, sy, s, s, COL_BG);
        }
    }
}

void erasePlayer(int y, int frame) {
    int count;
    const uint8_t* data = getFrameData(frame, count);
    const uint8_t (*pixels)[2] = (const uint8_t (*)[2])data;
    erasePixelArt(DINO_START_X, y, pixels, count);
}

void drawRunningFigure(int frame, int x, int y) {
    uint16_t bodyColor = gs.invincible ? RAINBOW[(millis() / 100) % 7] : COL_PLAYER;
    int count;
    const uint8_t* data = getFrameData(frame, count);
    const uint8_t (*pixels)[2] = (const uint8_t (*)[2])data;
    drawPixelArt(x, y, pixels, count, bodyColor);
}

void drawScaledBitmap(int x, int y, const unsigned char* bmp, int w, int h, int scale, uint16_t color) {
    int bytesPerRow = (w + 7) / 8;
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            int byteIdx = row * bytesPerRow + col / 8;
            int bitIdx = 7 - (col % 8);
            uint8_t b = pgm_read_byte(&bmp[byteIdx]);
            if (b & (1 << bitIdx)) {
                tft.fillRect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

// =============================================================================
// DRAWING - HAT PIXELS
// =============================================================================

static void drawHatPixels(int hatIdx, int baseX, int baseY, uint16_t color) {
    if (hatIdx < 0 || hatIdx >= NUM_HATS) return;
    int s = DINO_PIXEL_SCALE;
    int count = hatDefs[hatIdx].pixelCount;
    const uint8_t (*px)[2] = hatDefs[hatIdx].pixels;
    for (int i = 0; i < count; i++) {
        int sx = baseX + px[i][0] * s;
        int sy = baseY + (px[i][1] - 4) * s;
        if (sx >= 0 && sx + s <= SCR_W && sy >= 0 && sy + s <= SCR_H) {
            tft.fillRect(sx, sy, s, s, color);
        }
    }
}

// =============================================================================
// DRAWING - PLAYER DIFF (body + hat, minimal pixel updates)
// =============================================================================

static void drawPlayerDiff(int oldFrame, int oldY, int newFrame, int newY) {
    int s = DINO_PIXEL_SCALE;
    int oldBaseY = oldY + DINO_VISUAL_OFFSET;
    int newBaseY = newY + DINO_VISUAL_OFFSET;

    int oldCount, newCount;
    const uint8_t* oldData = getFrameData(oldFrame, oldCount);
    const uint8_t* newData = getFrameData(newFrame, newCount);
    const uint8_t (*oldPx)[2] = (const uint8_t (*)[2])oldData;
    const uint8_t (*newPx)[2] = (const uint8_t (*)[2])newData;

    bool colorChanged = gs.invincible;
    uint16_t bodyColor = gs.invincible ? RAINBOW[(millis() / 100) % 7] : COL_PLAYER;

    tft.startWrite();

    // Erase body pixels only in old frame
    for (int i = 0; i < oldCount; i++) {
        int osx = DINO_START_X + oldPx[i][0] * s;
        int osy = oldBaseY + (oldPx[i][1] - 4) * s;
        bool stillPresent = false;
        for (int j = 0; j < newCount; j++) {
            int nsx = DINO_START_X + newPx[j][0] * s;
            int nsy = newBaseY + (newPx[j][1] - 4) * s;
            if (osx == nsx && osy == nsy) { stillPresent = true; break; }
        }
        if (!stillPresent) {
            if (osx >= 0 && osx + s <= SCR_W && osy >= 0 && osy + s <= SCR_H)
                tft.fillRect(osx, osy, s, s, COL_BG);
        }
    }

    // Draw body pixels only in new frame (or all if color changed)
    for (int j = 0; j < newCount; j++) {
        int nsx = DINO_START_X + newPx[j][0] * s;
        int nsy = newBaseY + (newPx[j][1] - 4) * s;
        bool alreadyThere = false;
        if (!colorChanged) {
            for (int i = 0; i < oldCount; i++) {
                int osx = DINO_START_X + oldPx[i][0] * s;
                int osy = oldBaseY + (oldPx[i][1] - 4) * s;
                if (osx == nsx && osy == nsy) { alreadyThere = true; break; }
            }
        }
        if (!alreadyThere) {
            if (nsx >= 0 && nsx + s <= SCR_W && nsy >= 0 && nsy + s <= SCR_H) {
                uint16_t c = colorChanged ? bodyColor : ((newPx[j][1] <= 7) ? COL_PLAYER2 : bodyColor);
                tft.fillRect(nsx, nsy, s, s, c);
            }
        }
    }

    // Hat update: erase old hat if position or hat changed
    bool posChanged = (oldY != newY);
    bool hatChanged = (gs.equippedHat != prevEquippedHat);

    if (prevEquippedHat >= 0 && (posChanged || hatChanged)) {
        drawHatPixels(prevEquippedHat, DINO_START_X, oldBaseY, COL_BG);
    }
    if (gs.equippedHat >= 0 && (posChanged || hatChanged)) {
        drawHatPixels(gs.equippedHat, DINO_START_X, newBaseY, hatDefs[gs.equippedHat].color);
    }

    tft.endWrite();
}

// =============================================================================
// DRAWING - HUD
// =============================================================================

void drawScoreHUD() {
    if (gs.score == lastDrawnScore) return;
    int scoreX = SCR_W - 58 - 55;
    tft.fillRect(scoreX, 4, 50, 18, COL_BG);
    tft.setTextColor(COL_SCORE, COL_BG);
    tft.setTextSize(2);
    tft.setCursor(scoreX, 6);
    tft.print(gs.score);
    lastDrawnScore = gs.score;
}

void drawGaugeHUD() {
    int gaugeW = 50;
    int gaugeH = 8;
    int gaugeX = SCR_W - gaugeW - 8;
    int gaugeY = 6;

    bool invDot = (gs.invincibilityAvailable && !gs.invincibilityUsed);
    bool needsRedraw = false;

    if (gs.gaugeProgress != lastDrawnGaugeProgress ||
        gs.invincible != lastDrawnInvincible ||
        invDot != lastDrawnInvincibilityDot) {
        needsRedraw = true;
    }
    if (gs.invincible) needsRedraw = true;
    if (!needsRedraw) return;

    if (invDot) {
        tft.fillCircle(gaugeX - 12, gaugeY + 4, 4, COL_INVINCIBLE);
    } else if (lastDrawnInvincibilityDot) {
        tft.fillCircle(gaugeX - 12, gaugeY + 4, 5, COL_BG);
    }

    tft.fillRect(gaugeX, gaugeY, gaugeW, gaugeH, COL_BG);
    tft.drawRect(gaugeX, gaugeY, gaugeW, gaugeH, COL_WHITE);

    if (gs.invincible) {
        if ((millis() / 300) % 2 == 0) {
            tft.fillRect(gaugeX + 1, gaugeY + 1, gaugeW - 2, gaugeH - 2, COL_INVINCIBLE);
        }
    } else {
        int fillW = map(constrain(gs.gaugeProgress, 0, 100), 0, 100, 0, gaugeW - 2);
        if (fillW > 0) {
            tft.fillRect(gaugeX + 1, gaugeY + 1, fillW, gaugeH - 2, COL_GAUGE_FG);
        }
    }

    lastDrawnGaugeProgress = gs.gaugeProgress;
    lastDrawnInvincible = gs.invincible;
    lastDrawnInvincibilityDot = invDot;
}

// =============================================================================
// DRAWING - OBSTACLE (zero overdraw)
// =============================================================================

static void drawObstacleNoOverdraw(int ox, int topY, int obsH) {
    if (obsH <= 0) return;
    tft.fillRect(ox, topY, OBS_WIDTH, obsH, COL_OBSTACLE);
}

// =============================================================================
// DRAWING - GAME
// =============================================================================

static void fullEraseObstacle(int ox, int topY) {
    tft.fillRect(ox - OBS_CAP_EXTEND, topY, OBS_FULL_W, GROUND_Y - topY, COL_BG);
}

void drawGame() {
    if (screenNeedsFullDraw) {
        tft.fillScreen(COL_BG);
        tft.drawFastHLine(0, GROUND_Y, SCR_W, COL_GROUND);
        tft.drawFastHLine(0, GROUND_Y + 1, SCR_W, COL_GRAY);

        lastDrawnScore = -1;
        lastDrawnGaugeProgress = -1;
        lastDrawnInvincible = false;
        lastDrawnInvincibilityDot = false;
        prevDinoFrame = -1;
        prevEquippedHat = gs.equippedHat;
        for (int i = 0; i < MAX_OBSTACLES; i++) prevObsX[i] = -100;
        prevActiveObs = 0;
        screenNeedsFullDraw = false;
    }

    // --- Obstacles ---
    for (int i = gs.activeObstacles; i < prevActiveObs; i++) {
        if (prevObsX[i] >= -(int)OBS_FULL_W && prevObsX[i] < SCR_W)
            fullEraseObstacle(prevObsX[i], prevObsTopY[i]);
    }

    for (int i = 0; i < gs.activeObstacles; i++) {
        int ox = (int)obs.x[i];
        int topY = obs.topY[i];
        int obsH = GROUND_Y - topY;
        if (obsH <= 0) continue;

        bool onScreen = (ox > -(int)OBS_FULL_W && ox < SCR_W);
        bool hadPrev = (i < prevActiveObs &&
                        prevObsX[i] >= -(int)OBS_FULL_W &&
                        prevObsX[i] < SCR_W);

        if (!onScreen) {
            if (hadPrev) fullEraseObstacle(prevObsX[i], prevObsTopY[i]);
            continue;
        }

        int delta = 0;
        if (hadPrev) {
            delta = prevObsX[i] - ox;
            if (delta < 0 || delta > (int)OBS_FULL_W) {
                fullEraseObstacle(prevObsX[i], prevObsTopY[i]);
                delta = 0;
                hadPrev = false;
            }
        }

        if (hadPrev && prevObsTopY[i] < topY) {
            tft.fillRect(prevObsX[i] - OBS_CAP_EXTEND, prevObsTopY[i],
                         OBS_FULL_W + delta, topY - prevObsTopY[i], COL_BG);
        }

        tft.startWrite();
        drawObstacleNoOverdraw(ox, topY, obsH);
        if (hadPrev && delta > 0) {
            int trailX = ox + OBS_WIDTH + OBS_CAP_EXTEND;
            if (trailX < SCR_W)
                tft.fillRect(trailX, topY, delta, obsH, COL_BG);
        }
        tft.endWrite();
    }

    for (int i = 0; i < gs.activeObstacles; i++) {
        prevObsX[i] = (int)obs.x[i];
        prevObsTopY[i] = obs.topY[i];
    }
    prevActiveObs = gs.activeObstacles;

    // --- Player + Hat ---
    if (prevDinoFrame >= 0) {
        drawPlayerDiff(prevDinoFrame, prevDinoY, gs.currentFrame, gs.dinoY);
    } else {
        // First frame — full draw
        drawRunningFigure(gs.currentFrame, DINO_START_X, gs.dinoY + DINO_VISUAL_OFFSET);
        if (gs.equippedHat >= 0) {
            drawHatPixels(gs.equippedHat, DINO_START_X, gs.dinoY + DINO_VISUAL_OFFSET,
                          hatDefs[gs.equippedHat].color);
        }
    }
    prevDinoY = gs.dinoY;
    prevDinoFrame = gs.currentFrame;
    prevEquippedHat = gs.equippedHat;

    // Ground repair
    tft.drawFastHLine(0, GROUND_Y, SCR_W, COL_GROUND);
    tft.drawFastHLine(0, GROUND_Y + 1, SCR_W, COL_GRAY);

    drawScoreHUD();
    drawGaugeHUD();
}

// =============================================================================
// DRAWING - TITLE SCREEN (4 options: START, HATS, EXTRAS, CREDITS)
// =============================================================================

void drawTitleScreen() {
    bool selChanged = (gs.menuSelection != lastMenuSelection);

    if (screenNeedsFullDraw) {
        tft.fillScreen(COL_BG);

        tft.setTextSize(3);
        tft.setTextColor(COL_TITLE, COL_BG);
        tft.setCursor(60, 10);
        tft.print("CUBE");
        tft.setCursor(60, 38);
        tft.print("RUNNER 2");

        tft.setTextSize(1);
        tft.setTextColor(COL_GRAY, COL_BG);
        tft.setCursor(60, 68);
        tft.print("The Long Awaited Sequal");

        screenNeedsFullDraw = false;
        selChanged = true;
        lastMenuSelection = -1;
    }

    if (!selChanged) return;

    const char* options[] = {"START", "HATS", "EXTRAS", "CREDITS"};
    int menuY = 85;
    int menuSpacing = 20;

    for (int i = 0; i < 4; i++) {
        int y = menuY + i * menuSpacing;
        tft.fillRect(70, y - 2, 180, 18, COL_BG);

        if (gs.menuSelection == i) {
            tft.fillRect(90, y - 2, 140, 18, COL_MENU_SEL);
            tft.setTextSize(2);
            tft.setTextColor(COL_BG, COL_MENU_SEL);
            tft.setCursor(100, y);
            tft.print(options[i]);
            tft.setTextColor(COL_WHITE, COL_BG);
            tft.setCursor(75, y);
            tft.print(">");
        } else {
            tft.setTextSize(2);
            tft.setTextColor(COL_WHITE, COL_BG);
            tft.setCursor(100, y);
            tft.print(options[i]);
        }
    }

    lastMenuSelection = gs.menuSelection;
}

// =============================================================================
// DRAWING - HATS MENU
// =============================================================================

void drawHatsMenu() {
    // Static locals for dirty tracking
    static int lastHatSel = -1;
    static int lastTokens = -1;
    static uint8_t lastOwned = 0xFF;
    static int8_t lastEquipped = -2;

    bool needsRedraw = screenNeedsFullDraw ||
                       gs.hatMenuSelection != lastHatSel ||
                       gs.tokens != lastTokens ||
                       gs.ownedHats != lastOwned ||
                       gs.equippedHat != lastEquipped;

    if (!needsRedraw) return;

    tft.fillScreen(COL_BG);

    // Title
    tft.setTextSize(2);
    tft.setTextColor(COL_TITLE, COL_BG);
    tft.setCursor(20, 6);
    tft.print("HATS");

    // Token count
    tft.setTextColor(COL_SCORE, COL_BG);
    tft.setCursor(180, 6);
    tft.print("Tokens:");
    tft.print(gs.tokens);

    // Hat list
    int startY = 32;
    int spacing = 26;

    for (int i = 0; i < NUM_HATS; i++) {
        int y = startY + i * spacing;
        bool selected = (gs.hatMenuSelection == i);
        bool owned = (gs.ownedHats & (1 << i)) != 0;
        bool equipped = (gs.equippedHat == i);
        bool canBuy = (!owned && gs.tokens >= hatDefs[i].price);

        // Selection highlight
        if (selected) {
            tft.fillRect(14, y - 2, 296, 22, 0x18E3);  // dark highlight
            tft.setTextColor(COL_WHITE, 0x18E3);
            tft.setTextSize(2);
            tft.setCursor(16, y);
            tft.print(">");
        }

        // Hat color swatch
        tft.fillRect(36, y + 2, 12, 12, hatDefs[i].color);
        tft.drawRect(36, y + 2, 12, 12, COL_WHITE);

        // Hat name
        uint16_t bgCol = selected ? 0x18E3 : COL_BG;
        tft.setTextSize(2);
        tft.setTextColor(COL_WHITE, bgCol);
        tft.setCursor(54, y);
        tft.print(hatDefs[i].name);

        // Status / Price (right side)
        tft.setCursor(200, y);
        if (equipped) {
            tft.setTextColor(COL_TITLE, bgCol);
            tft.print("EQUIPPED");
        } else if (owned) {
            tft.setTextColor(COL_GAUGE_FG, bgCol);
            tft.print("OWNED");
        } else if (canBuy) {
            tft.setTextColor(COL_SCORE, bgCol);
            tft.print(hatDefs[i].price);
            tft.print("T BUY");
        } else {
            tft.setTextColor(COL_GRAY, bgCol);
            tft.print(hatDefs[i].price);
            tft.print("T");
        }
    }

    // Controls hint
    tft.setTextSize(1);
    tft.setTextColor(COL_GRAY, COL_BG);
    tft.setCursor(40, 164);
    tft.print("UP/DN:Navigate  A:Select  B:Back");

    lastHatSel = gs.hatMenuSelection;
    lastTokens = gs.tokens;
    lastOwned = gs.ownedHats;
    lastEquipped = gs.equippedHat;
    screenNeedsFullDraw = false;
}

// =============================================================================
// DRAWING - GAME OVER (with tokens earned)
// =============================================================================

void drawGameOver() {
    if (!screenNeedsFullDraw) return;

    tft.fillScreen(COL_BG);

    tft.setTextSize(3);
    tft.setTextColor(COL_OBSTACLE, COL_BG);
    tft.setCursor(55, 15);
    tft.print("GAME OVER");

    int sx = SCR_W / 2 - 15;
    int sy = 48;
    tft.fillRect(sx, sy, 30, 24, COL_WHITE);
    tft.fillRect(sx + 6, sy + 6, 6, 6, COL_BG);
    tft.fillRect(sx + 18, sy + 6, 6, 6, COL_BG);
    tft.fillRect(sx + 12, sy + 16, 6, 8, COL_BG);

    tft.setTextSize(2);
    tft.setTextColor(COL_SCORE, COL_BG);
    tft.setCursor(80, 82);
    tft.print("Score: ");
    tft.print(gs.score);

    tft.setTextColor(COL_WHITE, COL_BG);
    tft.setCursor(80, 104);
    tft.print("Best:  ");
    tft.print(gs.highScore);

    if (gs.tokensEarnedThisRun > 0) {
        tft.setTextColor(COL_SCORE, COL_BG);
        tft.setCursor(80, 126);
        tft.print("+");
        tft.print(gs.tokensEarnedThisRun);
        tft.print(" Token");
        if (gs.tokensEarnedThisRun > 1) tft.print("s");
    }

    tft.setTextSize(1);
    tft.setTextColor(COL_GRAY, COL_BG);
    tft.setCursor(100, 155);
    tft.print("Press A to continue");

    screenNeedsFullDraw = false;
}

// =============================================================================
// DRAWING - EXTRAS, CREDITS, SPECIAL DEATH (unchanged logic)
// =============================================================================

void drawExtrasMenu() {
    static int lastExtrasSel = -1;
    static int lastTokensDrawn = -1;
    static uint8_t lastOwnedHS = 0xFF;
    static int8_t lastEquipHS = -2;
    static int lastDrawnProgress = -1;
    static bool lastResetComplete = false;

    // Reset progress bar tracking
    bool holding = (resetHoldStart > 0 && !resetComplete);
    int progress = 0;
    if (holding) {
        unsigned long held = millis() - resetHoldStart;
        progress = min((int)(held / 50), 100);
    }

    // === FULL DRAW (screen entry only) ===
    if (screenNeedsFullDraw) {
        tft.fillScreen(COL_BG);

        // Title + tokens
        tft.setTextSize(2);
        tft.setTextColor(COL_TITLE, COL_BG);
        tft.setCursor(20, 6);
        tft.print("EXTRAS");

        tft.setTextColor(COL_SCORE, COL_BG);
        tft.setCursor(170, 6);
        tft.print("T:");
        tft.print(gs.tokens);

        // High score
        tft.setTextSize(1);
        tft.setTextColor(COL_GRAY, COL_BG);
        tft.setCursor(20, 28);
        tft.print("High Score: ");
        tft.print(gs.highScore);

        // Section label
        tft.setTextSize(1);
        tft.setTextColor(COL_TITLE, COL_BG);
        tft.setCursor(20, 44);
        tft.print("HEAD START");

        // Reset bar outline (always present)
        tft.drawRect(60, 138, 200, 12, COL_WHITE);

        // Controls hint
        tft.setTextSize(1);
        tft.setTextColor(COL_GRAY, COL_BG);
        tft.setCursor(20, 156);
        tft.print("A:Select B:Back  Hold OPT(5s):Reset");

        lastExtrasSel = -1;
        lastTokensDrawn = -1;
        lastOwnedHS = 0xFF;
        lastEquipHS = -2;
        lastDrawnProgress = -1;
        lastResetComplete = false;
        screenNeedsFullDraw = false;
    }

    // === RESET COMPLETE (one-time overlay) ===
    if (resetComplete && !lastResetComplete) {
        tft.fillRect(0, 40, SCR_W, 120, COL_BG);
        tft.setTextSize(2);
        tft.setTextColor(COL_GAUGE_FG, COL_BG);
        tft.setCursor(60, 70);
        tft.print("DATA CLEARED!");
        tft.setTextSize(1);
        tft.setTextColor(COL_GRAY, COL_BG);
        tft.setCursor(50, 100);
        tft.print("All progress has been reset");

        // Update token display
        tft.fillRect(170, 6, 150, 16, COL_BG);
        tft.setTextSize(2);
        tft.setTextColor(COL_SCORE, COL_BG);
        tft.setCursor(170, 6);
        tft.print("T:");
        tft.print(gs.tokens);

        // Update high score
        tft.fillRect(20, 28, 200, 10, COL_BG);
        tft.setTextSize(1);
        tft.setTextColor(COL_GRAY, COL_BG);
        tft.setCursor(20, 28);
        tft.print("High Score: ");
        tft.print(gs.highScore);

        lastResetComplete = true;
        return;
    }
    if (resetComplete) {
        // Only update progress bar area if needed
        if (progress != lastDrawnProgress) lastDrawnProgress = progress;
        return;
    }

    // === INCREMENTAL: Token count ===
    if (gs.tokens != lastTokensDrawn) {
        tft.fillRect(170, 6, 150, 16, COL_BG);
        tft.setTextSize(2);
        tft.setTextColor(COL_SCORE, COL_BG);
        tft.setCursor(170, 6);
        tft.print("T:");
        tft.print(gs.tokens);
        lastTokensDrawn = gs.tokens;
    }

    // === INCREMENTAL: Head start rows ===
    bool rowsChanged = (gs.extrasSelection != lastExtrasSel ||
                        gs.ownedHeadStarts != lastOwnedHS ||
                        gs.equippedHeadStart != lastEquipHS);

    if (rowsChanged) {
        const char* names[] = {"None", "Level 25", "Level 50"};
        int prices[] = {0, HEAD_START_PRICE_1, HEAD_START_PRICE_2};
        int startY = 56;
        int spacing = 22;

        for (int i = 0; i < 3; i++) {
            int y = startY + i * spacing;
            bool selected = (gs.extrasSelection == i);
            uint16_t bgCol = selected ? 0x18E3 : COL_BG;

            // Clear row
            tft.fillRect(14, y - 2, 296, 20, COL_BG);

            // Selection indicator
            if (selected) {
                tft.fillRect(14, y - 2, 296, 20, bgCol);
                tft.setTextSize(2);
                tft.setTextColor(COL_WHITE, bgCol);
                tft.setCursor(16, y);
                tft.print(">");
            }

            // Name
            tft.setTextSize(2);
            tft.setTextColor(COL_WHITE, bgCol);
            tft.setCursor(36, y);
            tft.print(names[i]);

            // Status (right side)
            tft.setCursor(190, y);
            if (i == 0) {
                // "None" option
                if (gs.equippedHeadStart == -1) {
                    tft.setTextColor(COL_TITLE, bgCol);
                    tft.print("ACTIVE");
                }
            } else {
                int hsIdx = i - 1;
                bool owned = (gs.ownedHeadStarts & (1 << hsIdx)) != 0;
                bool equipped = (gs.equippedHeadStart == hsIdx);
                bool canBuy = (!owned && gs.tokens >= prices[i]);

                if (equipped) {
                    tft.setTextColor(COL_TITLE, bgCol);
                    tft.print("ACTIVE");
                } else if (owned) {
                    tft.setTextColor(COL_GAUGE_FG, bgCol);
                    tft.print("OWNED");
                } else if (canBuy) {
                    tft.setTextColor(COL_SCORE, bgCol);
                    tft.print(prices[i]);
                    tft.print("T BUY");
                } else {
                    tft.setTextColor(COL_GRAY, bgCol);
                    tft.print(prices[i]);
                    tft.print("T");
                }
            }
        }

        lastExtrasSel = gs.extrasSelection;
        lastOwnedHS = gs.ownedHeadStarts;
        lastEquipHS = gs.equippedHeadStart;
    }

    // === INCREMENTAL: Reset progress bar ===
    if (progress != lastDrawnProgress) {
        int barX = 60;
        int barY = 138;
        int barW = 200;
        int barH = 12;

        if (progress > 0) {
            int fillW = map(progress, 0, 100, 0, barW - 2);
            uint16_t barCol = (progress > 80) ? 0xF800 : COL_SCORE;
            if (fillW > 0) {
                tft.fillRect(barX + 1, barY + 1, fillW, barH - 2, barCol);
            }
        } else if (lastDrawnProgress > 0) {
            // Released — clear bar
            tft.fillRect(barX + 1, barY + 1, barW - 2, barH - 2, COL_BG);
        }

        lastDrawnProgress = progress;
    }
}

void drawCreditsScreen() {
    if (!screenNeedsFullDraw) return;

    tft.fillScreen(COL_BG);

    tft.setTextSize(2);
    tft.setTextColor(COL_TITLE, COL_BG);
    tft.setCursor(100, 20);
    tft.print("CREDITS");

    tft.setTextColor(COL_WHITE, COL_BG);
    tft.setCursor(60, 60);
    tft.print("Created by:");
    tft.setTextColor(COL_SCORE, COL_BG);
    tft.setCursor(60, 85);
    tft.print("Maxx for Justin");

    tft.setTextSize(1);
    tft.setTextColor(COL_GRAY, COL_BG);
    tft.setCursor(60, 115);
    tft.print("Happy Birthday!!!");
    tft.setCursor(60, 128);
    tft.print("Feb 14, 26");

    tft.setTextColor(COL_GRAY, COL_BG);
    tft.setCursor(80, 155);
    tft.print("Press A or B to return");

    screenNeedsFullDraw = false;
}

void drawSpecialDeathAnimation() {
    int rainbowIdx = (millis() / 200) % 7;

    if (screenNeedsFullDraw) {
        tft.fillScreen(COL_BG);
        lastRainbowIdx = -1;
        specialPromptDrawn = false;
        screenNeedsFullDraw = false;
    }

    if (rainbowIdx != lastRainbowIdx) {
        uint16_t textCol = RAINBOW[rainbowIdx];

        tft.fillRect(50, 15, 220, 25, COL_BG);
        tft.setTextSize(2);
        tft.setTextColor(textCol, COL_BG);
        tft.setCursor(60, 20);
        tft.print("I've Ascended!");

        int bx = (SCR_W - SPECIAL_PATTERN_WIDTH * SPECIAL_PATTERN_SCALE) / 2;
        int by = (SCR_H - SPECIAL_PATTERN_HEIGHT * SPECIAL_PATTERN_SCALE) / 2;
        tft.fillRect(bx, by, SPECIAL_PATTERN_WIDTH * SPECIAL_PATTERN_SCALE,
                     SPECIAL_PATTERN_HEIGHT * SPECIAL_PATTERN_SCALE, COL_BG);
        drawScaledBitmap(bx, by, pattern_bitmap,
                         SPECIAL_PATTERN_WIDTH, SPECIAL_PATTERN_HEIGHT,
                         SPECIAL_PATTERN_SCALE, textCol);

        lastRainbowIdx = rainbowIdx;
    }

    if (millis() - gs.specialDeathStartTime >= SPECIAL_DEATH_DELAY && !specialPromptDrawn) {
        tft.setTextSize(1);
        tft.setTextColor(COL_GRAY, COL_BG);
        tft.setCursor(90, 150);
        tft.print("Press any button...");
        specialPromptDrawn = true;
    }
}