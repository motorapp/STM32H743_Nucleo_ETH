#ifndef ADC_TASK_H
#define ADC_TASK_H

#include "cmsis_os.h"
#include <stdbool.h>

// ADC task handle
extern osThreadId_t ADCTaskHandle;

// Set ADC enable
int setADCEnable(uint8_t enable);

// Get system temperature from ADC
float getSystemTemperature(void);

/* Task prototype */
void ADCTask(void *argument);

#endif /* ADC_TASK_H */
