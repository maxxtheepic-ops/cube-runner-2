#pragma once

#include <Arduino.h>

// Pixel art rendering
void drawPixelArt(int baseX, int baseY, const uint8_t pixels[][2], int count, uint16_t color);
void erasePixelArt(int baseX, int baseY, const uint8_t pixels[][2], int count);
void erasePlayer(int y, int frame);
void drawRunningFigure(int frame, int x, int y);
void drawScaledBitmap(int x, int y, const unsigned char* bmp, int w, int h, int scale, uint16_t color);

// HUD
void drawScoreHUD();
void drawGaugeHUD();

// Screens
void drawGame();
void drawGameOver();
void drawTitleScreen();
void drawExtrasMenu();
void drawCreditsScreen();
void drawSpecialDeathAnimation();
void drawHatsMenu();