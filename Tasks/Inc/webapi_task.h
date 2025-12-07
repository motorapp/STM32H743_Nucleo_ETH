#ifndef WEBAPI_TASK_H
#define WEBAPI_TASK_H

#include "cmsis_os.h"

// WebAPI task handle
extern osThreadId_t webapiTaskHandle;

/* Task prototype */
void WebAPITask(void *argument);

#endif /* WEBAPI_TASK_H */
