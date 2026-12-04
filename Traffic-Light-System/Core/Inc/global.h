/*
 * global.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdint.h>
#include "traffic_light.h"

#define BTN_MODE    0
#define BTN_SELECT  1
#define BTN_UP      2
#define BTN_DOWN    3

#define TIMER_STATE   0
#define TIMER_MSG     1
#define ALL_RED_TIME  1000

typedef enum {
    AUTO_INIT = 0,
    AUTO_ALL_RED,
    AUTO_RED1_GREEN2,
    AUTO_RED1_AMBER2,
    AUTO_GREEN1_RED2,
    AUTO_AMBER1_RED2,

    MAN_INIT,
    MAN_ALL_RED,
    MAN_RED1_GREEN2,
    MAN_RED1_AMBER2,
    MAN_GREEN1_RED2,
    MAN_AMBER1_RED2,

    TUNE_INIT,
    TUNE_SELECT,
    TUNE_ERROR
} SystemState_t;

typedef enum {
    TUNE_RED = 0,
    TUNE_GREEN,
    TUNE_AMBER
} TuneSelection_t;

extern SystemState_t status;

extern uint32_t time_red;
extern uint32_t time_green;
extern uint32_t time_amber;

extern TuneSelection_t tune_selection;

#endif
