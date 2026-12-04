#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>

#define MAX_TIMERS 10U
#define TIMER_CYCLE 10U

extern volatile uint8_t timer_flag[MAX_TIMERS];

void setTimer(uint8_t timer_id, uint32_t duration_ms);
void clearTimer(uint8_t timer_id);
void clearAllTimers(void);
void timerRun(void);
uint32_t getTimerRemainingMs(uint8_t timer_id);

#endif
