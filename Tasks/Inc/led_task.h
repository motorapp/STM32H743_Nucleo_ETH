#ifndef LED_TASK_H
#define LED_TASK_H

#include "cmsis_os.h"

#define LED_GREEN_MASK 1
#define LED_YELLOW_MASK  2
#define LED_RED_MASK  4

extern osThreadId_t ledTaskHandle;

/* Task prototype */
void LEDTask(void *argument);
uint8_t getLEDCommandState(void);

#endif /* LED_TASK_H */
