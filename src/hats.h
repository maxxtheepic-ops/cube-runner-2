#pragma once

#include <Arduino.h>
#include "config.h"

// =============================================================================
// HAT PIXEL ART
// Coordinates use the same system as player frames.
// y=4 is the top of the head, so y=0-3 sit above it.
// =============================================================================

static const uint8_t hat_cap[][2] = {
    {5,2}, {6,2},                                       // dome
    {3,3}, {4,3}, {5,3}, {6,3}, {7,3}, {8,3}            // brim
};
static const int hat_cap_count = 8;

static const uint8_t hat_tophat[][2] = {
    {5,0}, {6,0},                                        // top
    {5,1}, {6,1},                                        // body upper
    {5,2}, {6,2},                                        // body lower
    {4,3}, {5,3}, {6,3}, {7,3}                           // brim
};
static const int hat_tophat_count = 10;

static const uint8_t hat_crown[][2] = {
    {4,1}, {6,1},                                        // points
    {4,2}, {5,2}, {6,2}, {7,2},                          // body
    {4,3}, {5,3}, {6,3}, {7,3}                           // base
};
static const int hat_crown_count = 10;

static const uint8_t hat_wizard[][2] = {
    {6,0},                                               // tip
    {5,1}, {6,1},                                        // upper
    {5,2}, {6,2},                                        // middle
    {3,3}, {4,3}, {5,3}, {6,3}, {7,3}, {8,3}            // wide brim
};
static const int hat_wizard_count = 11;

static const uint8_t hat_halo[][2] = {
    {5,0}, {6,0},                                        // top
    {4,1}, {7,1},                                        // sides
    {5,2}, {6,2}                                         // bottom
};
static const int hat_halo_count = 6;

// =============================================================================
// HAT DEFINITIONS
// =============================================================================

struct HatDef {
    const char* name;
    int price;
    uint16_t color;
    const uint8_t (*pixels)[2];
    int pixelCount;
};

static const HatDef hatDefs[NUM_HATS] = {
    {"Cap",     5,   COL_HAT_CAP,     hat_cap,     hat_cap_count},
    {"Top Hat", 10,  COL_HAT_TOPHAT,  hat_tophat,  hat_tophat_count},
    {"Crown",   25,  COL_HAT_CROWN,   hat_crown,   hat_crown_count},
    {"Wizard",  50,  COL_HAT_WIZARD,  hat_wizard,  hat_wizard_count},
    {"Halo",    100, COL_HAT_HALO,    hat_halo,    hat_halo_count},
};