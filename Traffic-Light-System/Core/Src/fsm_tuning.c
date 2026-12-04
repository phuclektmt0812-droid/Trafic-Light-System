
#include "fsm_tuning.h"
#include "global.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "button.h"
#include "lcd.h"
#include <stdio.h>

#define TIME_STEP   1000
#define TIME_MIN    1000

#define RED_MAX     70000
#define GREEN_MAX   60000
#define AMBER_MAX   10000

#define ERROR_TIME  2000

static uint32_t tune_red;
static uint32_t tune_green;
static uint32_t tune_amber;

static uint8_t select_pending = 0;

static uint32_t *selected_value(void) {
    if (tune_selection == TUNE_RED) {
        return &tune_red;
    }

    if (tune_selection == TUNE_GREEN) {
        return &tune_green;
    }

    return &tune_amber;
}

static uint32_t selected_max(void) {
    if (tune_selection == TUNE_RED) {
        return RED_MAX;
    }

    if (tune_selection == TUNE_GREEN) {
        return GREEN_MAX;
    }

    return AMBER_MAX;
}

static void display_tuning(void) {
    char line1[40];
    char line2[40];
    const char *name;

    if (tune_selection == TUNE_RED) {
        name = "Red";
    } else if (tune_selection == TUNE_GREEN) {
        name = "Green";
    } else {
        name = "Amber";
    }

    snprintf(line1, sizeof(line1), "Edit %s: %02lus", name,
             (unsigned long)(*selected_value() / 1000));

    snprintf(line2, sizeof(line2), "R:%02lu G:%02lu A:%02lu",
             (unsigned long)(tune_red / 1000),
             (unsigned long)(tune_green / 1000),
             (unsigned long)(tune_amber / 1000));

    LCD_PrintLine(0, line1);
    LCD_PrintLine(1, line2);
}

static void display_error(void) {
    LCD_PrintLine(0, "INVALID VALUES");
    LCD_PrintLine(1, "Need R=G+A A<=G");
}

static uint8_t step_requested(uint8_t button) {
    uint8_t pressed = isButtonPressed(button);
    uint8_t held = isButtonLongPressed(button);

    return (pressed || held);
}

static uint8_t values_valid(void) {
    return (tune_red >= TIME_MIN &&
            tune_red <= RED_MAX &&
            tune_green >= TIME_MIN &&
            tune_green <= GREEN_MAX &&
            tune_amber >= TIME_MIN &&
            tune_amber <= AMBER_MAX &&
            tune_red == tune_green + tune_amber &&
            tune_amber <= tune_green);
}

static void select_next(void) {
    if (tune_selection == TUNE_RED) {
        tune_selection = TUNE_GREEN;
    } else if (tune_selection == TUNE_GREEN) {
        tune_selection = TUNE_AMBER;
    } else {
        tune_selection = TUNE_RED;
    }
}

void fsm_tuning_run(void) {
    uint8_t changed;
    uint32_t *value;

    switch (status) {

        case TUNE_INIT:

            traffic_set_both(TL_RED, TL_RED);

            clearAllTimers();
            button_clear_flags();

            select_pending = 0;

            tune_selection = TUNE_RED;

            tune_red = time_red;
            tune_green = time_green;
            tune_amber = time_amber;

            display_tuning();

            status = TUNE_SELECT;

            break;

        case TUNE_SELECT:

            /* Long press SELECT: exit tuning mode */
            if (isButtonLongPressed(BTN_SELECT)) {

                select_pending = 0;

                isButtonPressed(BTN_SELECT);
                isButtonReleased(BTN_SELECT);

                status = AUTO_INIT;

                break;
            }

            /* MODE: confirm and save configuration */
            if (isButtonPressed(BTN_MODE)) {

                select_pending = 0;

                if (values_valid()) {

                    time_red = tune_red;
                    time_green = tune_green;
                    time_amber = tune_amber;

                    status = AUTO_INIT;

                } else {

                    setTimer(TIMER_MSG, ERROR_TIME);

                    display_error();

                    status = TUNE_ERROR;
                }

                break;
            }

            changed = 0;

            /* SELECT press: wait for release or long press */
            if (isButtonPressed(BTN_SELECT)) {
                select_pending = 1;
            }

            /* SELECT release: change selected parameter */
            if (isButtonReleased(BTN_SELECT)) {

                if (select_pending) {

                    select_next();

                    changed = 1;
                }

                select_pending = 0;
            }

            value = selected_value();

            /* UP: increase selected time */
            if (step_requested(BTN_UP)) {

                if (*value + TIME_STEP <= selected_max()) {

                    *value += TIME_STEP;

                    changed = 1;
                }
            }

            /* DOWN: decrease selected time */
            if (step_requested(BTN_DOWN)) {

                if (*value >= TIME_MIN + TIME_STEP) {

                    *value -= TIME_STEP;

                    changed = 1;
                }
            }

            if (changed) {
                display_tuning();
            }

            break;

        case TUNE_ERROR:

            if (timer_flag[TIMER_MSG]) {

                button_clear_flags();

                select_pending = 0;

                display_tuning();

                status = TUNE_SELECT;
            }

            break;

        default:

            break;
    }
}
