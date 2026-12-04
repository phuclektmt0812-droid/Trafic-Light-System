/*
 * fsm_manual.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#include "fsm_manual.h"
#include "global.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "button.h"
#include "lcd.h"
#include <string.h>

static char previous_manual_line[17];

static void display_manual(void) {
    const char *line = "MAN: ALL RED";

    switch (status) {
        case MAN_RED1_GREEN2: line = "MAN: R1-G2"; break;
        case MAN_RED1_AMBER2: line = "MAN: R1-Y2"; break;
        case MAN_GREEN1_RED2: line = "MAN: G1-R2"; break;
        case MAN_AMBER1_RED2: line = "MAN: Y1-R2"; break;
        default: break;
    }

    if (strcmp(line, previous_manual_line) != 0) {
        LCD_PrintLine(0, line);
        strcpy(previous_manual_line, line);
    }
}

void fsm_manual_run(void) {
    if (status >= MAN_INIT && status <= MAN_AMBER1_RED2) {
        display_manual();
    }

    switch (status) {
        case MAN_INIT:
            previous_manual_line[0] = '\0';
            traffic_set_both(TL_RED, TL_RED);
            clearAllTimers();
            button_clear_flags();
            status = MAN_ALL_RED;
            break;

        case MAN_ALL_RED:
            if (isButtonPressed(BTN_MODE)) {
                status = TUNE_INIT;
                break;
            }

            if (isButtonPressed(BTN_SELECT)) {
                traffic_set_both(TL_RED, TL_GREEN);
                status = MAN_RED1_GREEN2;
            }
            break;

        case MAN_RED1_GREEN2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = TUNE_INIT;
                break;
            }

            if (isButtonPressed(BTN_SELECT)) {
                traffic_set_both(TL_RED, TL_AMBER);
                status = MAN_RED1_AMBER2;
            }
            break;

        case MAN_RED1_AMBER2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = TUNE_INIT;
                break;
            }

            if (isButtonPressed(BTN_SELECT)) {
                traffic_set_both(TL_GREEN, TL_RED);
                status = MAN_GREEN1_RED2;
            }
            break;

        case MAN_GREEN1_RED2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = TUNE_INIT;
                break;
            }

            if (isButtonPressed(BTN_SELECT)) {
                traffic_set_both(TL_AMBER, TL_RED);
                status = MAN_AMBER1_RED2;
            }
            break;

        case MAN_AMBER1_RED2:
            if (isButtonPressed(BTN_MODE)) {
                traffic_set_both(TL_RED, TL_RED);
                status = TUNE_INIT;
                break;
            }

            if (isButtonPressed(BTN_SELECT)) {
                traffic_set_both(TL_RED, TL_GREEN);
                status = MAN_RED1_GREEN2;
            }
            break;

        default:
            break;
    }
}
