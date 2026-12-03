/*
 * traffic_light.c
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */


#include "traffic_light.h"
#include "main.h"

static TrafficColor_t current_color[2] = {
    TL_OFF,
    TL_OFF
};

static void write_road_pins(uint8_t road, TrafficColor_t color) {
    uint8_t a = TL_OFF_A;
    uint8_t b = TL_OFF_B;

    switch (color) {
        case TL_RED:
            a = TL_RED_A;
            b = TL_RED_B;
            break;

        case TL_AMBER:
            a = TL_AMBER_A;
            b = TL_AMBER_B;
            break;

        case TL_GREEN:
            a = TL_GREEN_A;
            b = TL_GREEN_B;
            break;

        case TL_OFF:
        default:
            a = TL_OFF_A;
            b = TL_OFF_B;
            break;
    }

    if (road == 1) {
        HAL_GPIO_WritePin(
            TL1_A_GPIO_Port,
            TL1_A_Pin,
            a ? GPIO_PIN_SET : GPIO_PIN_RESET
        );

        HAL_GPIO_WritePin(
            TL1_B_GPIO_Port,
            TL1_B_Pin,
            b ? GPIO_PIN_SET : GPIO_PIN_RESET
        );

        current_color[0] = color;
    }
    else if (road == 2) {
        HAL_GPIO_WritePin(
            TL2_A_GPIO_Port,
            TL2_A_Pin,
            a ? GPIO_PIN_SET : GPIO_PIN_RESET
        );

        HAL_GPIO_WritePin(
            TL2_B_GPIO_Port,
            TL2_B_Pin,
            b ? GPIO_PIN_SET : GPIO_PIN_RESET
        );

        current_color[1] = color;
    }
}

/* Hardware interlock preventing dual-GREEN states */
void traffic_set(uint8_t road, TrafficColor_t color) {
    if (road == 1) {
        if (color == TL_GREEN && current_color[1] == TL_GREEN) {
            write_road_pins(2, TL_RED);
        }

        write_road_pins(1, color);
    }
    else if (road == 2) {
        if (color == TL_GREEN && current_color[0] == TL_GREEN) {
            write_road_pins(1, TL_RED);
        }

        write_road_pins(2, color);
    }
}

void traffic_set_both(
    TrafficColor_t road1,
    TrafficColor_t road2
) {
    if (road1 == TL_GREEN && road2 == TL_GREEN) {
        road2 = TL_RED;
    }

    if (road1 == TL_GREEN) {
        write_road_pins(2, road2);
        write_road_pins(1, road1);
    }
    else {
        write_road_pins(1, road1);
        write_road_pins(2, road2);
    }
}


