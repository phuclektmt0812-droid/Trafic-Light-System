#include "main.h"
#include "scheduler.h"

static volatile sTask SCH_tasks_G[SCH_MAX_TASKS];
static volatile uint32_t SCH_count = 0U;
static uint32_t SCH_next_id = 1U;

#define ENTER_CRITICAL()  uint32_t _pm = __get_PRIMASK(); __disable_irq()
#define EXIT_CRITICAL()   __set_PRIMASK(_pm)

static void SCH_copy_task(sTask *dst, uint32_t index) {
    dst->pTask = SCH_tasks_G[index].pTask;
    dst->Delay = SCH_tasks_G[index].Delay;
    dst->Period = SCH_tasks_G[index].Period;
    dst->RunMe = SCH_tasks_G[index].RunMe;
    dst->TaskID = SCH_tasks_G[index].TaskID;
}

static void SCH_copy_slot(uint32_t dst, uint32_t src) {
    SCH_tasks_G[dst].pTask = SCH_tasks_G[src].pTask;
    SCH_tasks_G[dst].Delay = SCH_tasks_G[src].Delay;
    SCH_tasks_G[dst].Period = SCH_tasks_G[src].Period;
    SCH_tasks_G[dst].RunMe = SCH_tasks_G[src].RunMe;
    SCH_tasks_G[dst].TaskID = SCH_tasks_G[src].TaskID;
}

static void SCH_refresh_head(void) {
    if (SCH_count > 0U && SCH_tasks_G[0].Delay == 0U) {
        SCH_tasks_G[0].RunMe = 1U;
    }
}

static void SCH_remove_at(uint32_t index) {
    for (uint32_t i = index; i + 1U < SCH_count; i++) {
        SCH_copy_slot(i, i + 1U);
    }
    SCH_count--;
}

static uint32_t SCH_insert(void (*pFunc)(void), uint32_t delay,
                           uint32_t period, uint32_t id) {
    ENTER_CRITICAL();

    if (SCH_count >= SCH_MAX_TASKS) {
        EXIT_CRITICAL();
        return NO_TASK_ID;
    }

    uint32_t position = 0U;
    while (position < SCH_count && delay >= SCH_tasks_G[position].Delay) {
        delay -= SCH_tasks_G[position].Delay;
        position++;
    }

    for (uint32_t i = SCH_count; i > position; i--) {
        SCH_copy_slot(i, i - 1U);
    }

    SCH_tasks_G[position].pTask = pFunc;
    SCH_tasks_G[position].Delay = delay;
    SCH_tasks_G[position].Period = period;
    SCH_tasks_G[position].RunMe = 0U;
    SCH_tasks_G[position].TaskID = id;
    SCH_count++;

    if (position + 1U < SCH_count) {
        SCH_tasks_G[position + 1U].Delay -= delay;
    }

    SCH_refresh_head();
    EXIT_CRITICAL();
    return id;
}

void SCH_Init(void) {
    ENTER_CRITICAL();
    SCH_count = 0U;
    SCH_next_id = 1U;

    for (uint32_t i = 0U; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask = 0;
        SCH_tasks_G[i].Delay = 0U;
        SCH_tasks_G[i].Period = 0U;
        SCH_tasks_G[i].RunMe = 0U;
        SCH_tasks_G[i].TaskID = NO_TASK_ID;
    }

    EXIT_CRITICAL();
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t delay, uint32_t period) {
    uint32_t id;
    if (pFunc == 0) return NO_TASK_ID;

    ENTER_CRITICAL();
    id = SCH_next_id++;
    if (SCH_next_id == NO_TASK_ID) SCH_next_id = 1U;
    EXIT_CRITICAL();

    return SCH_insert(pFunc, delay, period, id);
}

void SCH_Update(void) {
    if (SCH_count == 0U) return;
    if (SCH_tasks_G[0].Delay > 0U) SCH_tasks_G[0].Delay--;
    if (SCH_tasks_G[0].Delay == 0U) SCH_tasks_G[0].RunMe = 1U;
}

void SCH_Dispatch_Tasks(void) {
    for (;;) {
        sTask task;
        ENTER_CRITICAL();

        if (SCH_count == 0U || SCH_tasks_G[0].RunMe == 0U) {
            EXIT_CRITICAL();
            return;
        }

        SCH_copy_task(&task, 0U);
        SCH_remove_at(0U);
        SCH_refresh_head();
        EXIT_CRITICAL();

        task.pTask();

        if (task.Period > 0U) {
            (void)SCH_insert(task.pTask, task.Period, task.Period, task.TaskID);
        }
    }
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (taskID == NO_TASK_ID) return 0U;

    ENTER_CRITICAL();
    for (uint32_t i = 0U; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            if (i + 1U < SCH_count) {
                SCH_tasks_G[i + 1U].Delay += SCH_tasks_G[i].Delay;
            }
            SCH_remove_at(i);
            if (i == 0U) SCH_refresh_head();
            EXIT_CRITICAL();
            return 1U;
        }
    }

    EXIT_CRITICAL();
    return 0U;
}
