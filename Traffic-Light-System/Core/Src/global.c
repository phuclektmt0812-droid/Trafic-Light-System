/*
 * global.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#include "global.h"

SystemState_t status = AUTO_INIT;

uint32_t time_green = 3000;
uint32_t time_amber = 1000;
uint32_t time_red = 4000;

TuneSelection_t tune_selection = TUNE_RED;

