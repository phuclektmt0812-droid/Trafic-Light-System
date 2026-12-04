
#include "main.h"
#include "button.h"

#define BUTTON_IS_PRESSED       GPIO_PIN_RESET
#define BUTTON_IS_RELEASED      GPIO_PIN_SET

#define BUTTON_DEBOUNCE_TIME    3
#define BUTTON_LONG_PRESS_TIME  100
#define BUTTON_REPEAT_TIME      20

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    GPIO_PinState lastState;
    unsigned char debounceCounter;
    unsigned char pressedFlag;
    unsigned char longPressedFlag;
    uint8_t releasedFlag;
    unsigned int holdCounter;
} Button_TypeDef;

static Button_TypeDef buttons[BUTTON_COUNT] = {
    {BTN1_A_GPIO_Port, BTN1_A_Pin, GPIO_PIN_SET, 0, 0, 0, 0, 0},
    {BTN1_B_GPIO_Port, BTN1_B_Pin, GPIO_PIN_SET, 0, 0, 0, 0, 0},
    {BTN2_A_GPIO_Port, BTN2_A_Pin, GPIO_PIN_SET, 0, 0, 0, 0, 0},
    {BTN2_B_GPIO_Port, BTN2_B_Pin, GPIO_PIN_SET, 0, 0, 0, 0, 0}
};

void button_reading(void) {
    for (unsigned char i = 0; i < BUTTON_COUNT; i++) {

        GPIO_PinState rawState =
            HAL_GPIO_ReadPin(buttons[i].port, buttons[i].pin);

        if (rawState == buttons[i].lastState) {
            buttons[i].debounceCounter = 0;
        } else {
            buttons[i].debounceCounter++;

            if (buttons[i].debounceCounter >= BUTTON_DEBOUNCE_TIME) {
                buttons[i].lastState = rawState;
                buttons[i].debounceCounter = 0;

                if (rawState == BUTTON_IS_PRESSED) {
                    buttons[i].pressedFlag = 1;
                    buttons[i].holdCounter = 0;
                    buttons[i].longPressedFlag = 0;
                    buttons[i].releasedFlag = 0;
                } else {
                    buttons[i].releasedFlag = 1;
                    buttons[i].holdCounter = 0;
                }
            }
        }

        if (buttons[i].lastState == BUTTON_IS_PRESSED) {
            buttons[i].holdCounter++;

            if (buttons[i].holdCounter >= BUTTON_LONG_PRESS_TIME &&
                ((buttons[i].holdCounter - BUTTON_LONG_PRESS_TIME) %
                 BUTTON_REPEAT_TIME) == 0) {
                buttons[i].longPressedFlag = 1;
            }
        }
    }
}

void button_clear_flags(void) {
    for (unsigned char i = 0; i < BUTTON_COUNT; i++) {
        buttons[i].pressedFlag = 0;
        buttons[i].longPressedFlag = 0;
        buttons[i].releasedFlag = 0;
        buttons[i].holdCounter = 0;
        buttons[i].debounceCounter = 0;
    }
}

unsigned char isButtonPressed(unsigned char index) {
    if (index >= BUTTON_COUNT) {
        return 0;
    }

    if (buttons[index].pressedFlag) {
        buttons[index].pressedFlag = 0;
        return 1;
    }

    return 0;
}

unsigned char isButtonLongPressed(unsigned char index) {
    if (index >= BUTTON_COUNT) {
        return 0;
    }

    if (buttons[index].longPressedFlag) {
        buttons[index].longPressedFlag = 0;
        return 1;
    }

    return 0;
}

unsigned char isButtonReleased(unsigned char index) {
    if (index >= BUTTON_COUNT) {
        return 0;
    }

    if (buttons[index].releasedFlag) {
        buttons[index].releasedFlag = 0;
        return 1;
    }

    return 0;
}
