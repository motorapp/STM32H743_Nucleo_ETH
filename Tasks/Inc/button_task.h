#ifndef BUTTON_TASK_H
#define BUTTON_TASK_H

#include "cmsis_os.h"
#include <stdbool.h>

// Button task handle
extern osThreadId_t buttonTaskHandle;

/* Task prototype */
void ButtonTask(void *argument);
bool getButtonState(void);

#endif /* BUTTON_TASK_H */
