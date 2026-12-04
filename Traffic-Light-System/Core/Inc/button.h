/*
 * button.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Windows
 */

#ifndef BUTTON_H
#define BUTTON_H

#define BUTTON_COUNT 4

void button_reading(void);
void button_clear_flags(void);
unsigned char isButtonPressed(unsigned char index);
unsigned char isButtonLongPressed(unsigned char index);
unsigned char isButtonReleased(unsigned char index);

#endif
