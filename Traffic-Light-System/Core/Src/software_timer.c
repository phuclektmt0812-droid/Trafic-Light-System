#include "software_timer.h"
#include "main.h"

static volatile uint32_t timer_counter[MAX_TIMERS];
volatile uint8_t timer_flag[MAX_TIMERS];

void setTimer(uint8_t timer_id, uint32_t duration_ms) {
    uint32_t primask;

    if (timer_id >= MAX_TIMERS) return;

    primask = __get_PRIMASK();
    __disable_irq();
    timer_counter[timer_id] = (duration_ms + TIMER_CYCLE - 1U) / TIMER_CYCLE;
    timer_flag[timer_id] = 0U;
    __set_PRIMASK(primask);
}

void clearTimer(uint8_t timer_id) {
    uint32_t primask;

    if (timer_id >= MAX_TIMERS) return;

    primask = __get_PRIMASK();
    __disable_irq();
    timer_counter[timer_id] = 0U;
    timer_flag[timer_id] = 0U;
    __set_PRIMASK(primask);
}

void clearAllTimers(void) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (uint8_t i = 0U; i < MAX_TIMERS; i++) {
        timer_counter[i] = 0U;
        timer_flag[i] = 0U;
    }

    __set_PRIMASK(primask);
}

void timerRun(void) {
    for (uint8_t i = 0U; i < MAX_TIMERS; i++) {
        if (timer_counter[i] > 0U) {
            timer_counter[i]--;
            if (timer_counter[i] == 0U) timer_flag[i] = 1U;
        }
    }
}

uint32_t getTimerRemainingMs(uint8_t timer_id) {
    uint32_t ticks;
    uint32_t primask;

    if (timer_id >= MAX_TIMERS) return 0U;

    primask = __get_PRIMASK();
    __disable_irq();
    ticks = timer_counter[timer_id];
    __set_PRIMASK(primask);

    return ticks * TIMER_CYCLE;
}
