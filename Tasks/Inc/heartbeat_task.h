#ifndef HEARTBEAT_TASK_H
#define HEARTBEAT_TASK_H

#include "cmsis_os.h"
#include "stm32h7xx_hal.h"

#define HEARTBEAT_PERIOD_MIN 0.2
#define HEARTBEAT_PERIOD_MAX 5.0

// Heart beat task handle
extern osThreadId_t heartbeatTaskHandle;
extern TIM_HandleTypeDef htim7;

void HeartbeatTask(void *argument);
uint8_t getHeartbeatEnable(void);
int setHeartbeatEnable(uint8_t enable);
float getHeartbeatPeriod(void);
int setHeartbeatPeriod(float period);

#endif
