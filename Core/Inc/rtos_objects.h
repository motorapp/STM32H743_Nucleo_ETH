#ifndef RTOS_OBJECTS_H
#define RTOS_OBJECTS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "cmsis_os.h"
#include "stm32h7xx_hal.h"
#include <stdint.h>

// Queue we receive LED commands from
extern osMessageQueueId_t ledQueueHandle;
// Queue for button state change
extern osMessageQueueId_t btnUpdateQueueHandle;
// Queue for heartbeat
extern osMessageQueueId_t heartBeatQueueHandle;
// Queue for updating webClients
extern osMessageQueueId_t updateWebClientsQueueHandle;
// Queue for new adc measurements
extern osMessageQueueId_t adcQueueHandle;

// WebAPI mutex
extern osMutexId_t webClientsMutex;
// Heartbeat mutex
extern osMutexId_t heartBeatMutex;

/* Create queues, mutexes, tasks (call after osKernelInitialize) */
void RTOS_Objects_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* RTOS_OBJECTS_H */
