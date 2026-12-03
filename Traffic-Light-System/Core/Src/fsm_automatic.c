/*
 * fsm_automatic.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#include "fsm_automatic.h"
#include "global.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "button.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>

static char previous_auto_line[17];

static uint32_t remaining_seconds(void) {
    uint32_t ms = getTimerRemainingMs(TIMER_STATE);
    return (ms + 999U) / 1000U;
}

static void display_automatic(void) {
    char line[17];
    uint32_t seconds = remaining_seconds();
    uint32_t red1 = seconds;
    uint32_t red2 = seconds;

    switch (status) {
        case AUTO_RED1_GREEN2:
            red1 = (getTimerRemainingMs(TIMER_STATE) + time_amber + 999U) / 1000U;
            snprintf(line, sizeof(line), "L1:R %02lu L2:G %02lu",
                     (unsigned long)red1, (unsigned long)seconds);
            break;
        case AUTO_RED1_AMBER2:
            snprintf(line, sizeof(line), "L1:R %02lu L2:Y %02lu",
                     (unsigned long)seconds, (unsigned long)seconds);
            break;
        case AUTO_GREEN1_RED2:
            red2 = (getTimerRemainingMs(TIMER_STATE) + time_amber + 999U) / 1000U;
            snprintf(line, sizeof(line), "L1:G %02lu L2:R %02lu",
                     (unsigned long)seconds, (unsigned long)red2);
            break;
        case AUTO_AMBER1_RED2:
            snprintf(line, sizeof(line), "L1:Y %02lu L2:R %02lu",
                     (unsigned long)seconds, (unsigned long)seconds);
            break;
        default:
            snprintf(line, sizeof(line), "AUTO ALL RED");
            break;
    }

    if (strcmp(line, previous_auto_line) != 0) {
        LCD_PrintLine(0, line);
        strcpy(previous_auto_line, line);
    }
}

void fsm_automatic_run(void) {
    if (status >= AUTO_INIT && status <= AUTO_AMBER1_RED2) {
        display_automatic();
    }

    switch (status) {
        case AUTO_INIT:
            previous_auto_line[0] = '\0';
            traffic_set_both(TL_RED, TL_RED);
            clearAllTimers();
            button_clear_flags();
            setTimer(TIMER_STATE, ALL_RED_TIME);
            status = AUTO_ALL_RED;
            break;

        case AUTO_ALL_RED:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = MAN_INIT;
                break;
            }

            if (timer_flag[TIMER_STATE]) {
                traffic_set_both(TL_RED, TL_GREEN);
                setTimer(TIMER_STATE, time_green);
                status = AUTO_RED1_GREEN2;
            }
            break;

        case AUTO_RED1_GREEN2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = MAN_INIT;
                break;
            }

            if (timer_flag[TIMER_STATE]) {
                traffic_set_both(TL_RED, TL_AMBER);
                setTimer(TIMER_STATE, time_amber);
                status = AUTO_RED1_AMBER2;
            }
            break;

        case AUTO_RED1_AMBER2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = MAN_INIT;
                break;
            }

            if (timer_flag[TIMER_STATE]) {
                traffic_set_both(TL_GREEN, TL_RED);
                setTimer(TIMER_STATE, time_green);
                status = AUTO_GREEN1_RED2;
            }
            break;

        case AUTO_GREEN1_RED2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = MAN_INIT;
                break;
            }

            if (timer_flag[TIMER_STATE]) {
                traffic_set_both(TL_AMBER, TL_RED);
                setTimer(TIMER_STATE, time_amber);
                status = AUTO_AMBER1_RED2;
            }
            break;

        case AUTO_AMBER1_RED2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = MAN_INIT;
                break;
            }

            if (timer_flag[TIMER_STATE]) {
                traffic_set_both(TL_RED, TL_GREEN);
                setTimer(TIMER_STATE, time_green);
                status = AUTO_RED1_GREEN2;
            }
            break;

        default:
            break;
    }
}
