#include "heartbeat_task.h"
#include "led_task.h"
#include "rtos_objects.h"
#include "main.h"
#include "stm32h7xx_nucleo.h"
#include "cmsis_os.h"
#include "queue.h"

// Heart beat task handle
osThreadId_t heartbeatTaskHandle;

// LED command state
static volatile uint8_t g_HeartBeatEnable = 0;
static volatile float   g_HeartBeatPeriod = 1.0;

// Use TIM structure defined in main.c
extern TIM_HandleTypeDef htim7;

/** @brief Returns the heart beat enable state
  * @return Heart beat enable 0 = Disabled, 1 = Enabled.
  */
uint8_t getHeartbeatEnable(void) {
    return g_HeartBeatEnable;
}

/** @brief Set the heart beat enable state
  * \param[in] enable - 0 = Disable, 1 = Enable
  * @return Success = 0, Fail = 1
  */
int setHeartbeatEnable(uint8_t enable) {
    // Check for work
    if (g_HeartBeatEnable == enable) {
        // Nothing to do
        return 0;
    }
    HAL_StatusTypeDef status = HAL_OK;
    g_HeartBeatEnable = enable;
    if (enable) {
        if (HAL_OK != (status = HAL_TIM_Base_Start_IT(&htim7))) {
            // HAL error
            return 1;
        }
    }
    else {
        if (HAL_OK != (status = HAL_TIM_Base_Stop_IT(&htim7))) {
            // HAL error
            return 1;
        }
        // Ensure HeartbeatTask isn't executing
        if (osMutexAcquire(heartBeatMutex, osWaitForever) == osOK) {
            // Snapshot LED command state
            uint8_t cmdState = getLEDCommandState();
            uint8_t redLEDState = ((cmdState & LED_RED_MASK) == LED_RED_MASK) ? 1 : 0;
            // Red LED on?
            if (1 == redLEDState) {
                // Turn off red led cmd bit
                cmdState = (cmdState & (~LED_RED_MASK));
                // Put LED command to queue
                osMessageQueuePut(ledQueueHandle, &cmdState, 0, 0);
                // Release the mutex
                osMutexRelease(heartBeatMutex);
                // All OK
                return 0;
            }
            else {
                // Release the mutex
                osMutexRelease(heartBeatMutex);
            }
        }
    }
    // No LED state change to trigger update of webClients
    uint8_t notify = 1;
    // Queue state update for webclients
    osMessageQueuePut(updateWebClientsQueueHandle, &notify, 0, 0);
    // All OK
    return 0;
}

/** @brief Returns the heart beat period in seconds
  * @return heart beat period in seconds
  */
float getHeartbeatPeriod(void) {
    return g_HeartBeatPeriod;
}

/** @brief Set the heart beat period
  * \param[in] period - heart beat period in seconds
  * @return Success = 0, Fail = 1
  */
int setHeartbeatPeriod(float period) {
    // Check for work
    if (g_HeartBeatPeriod == period) {
        // Nothing to do
        return 0;
    }
    int status = 0;
    period = period * 100.0;
    period = floor(period) / 100.0;
    if (period >= HEARTBEAT_PERIOD_MIN && period <= HEARTBEAT_PERIOD_MAX) {
        // Set g_HeartBeatPeriod
        g_HeartBeatPeriod = period;
        // Change timer period
        double timPrescaler = 59999.0;
        double srcClkFreq = 240000000.0;
        double calcPeriod = period / 2.0;
        double counterFreq = (srcClkFreq / (timPrescaler + 1.0));
        uint32_t timPeriod = (uint32_t)((counterFreq * calcPeriod) - 1.0);

        TIM_MasterConfigTypeDef sMasterConfig = {0};

        htim7.Instance = TIM7;
        htim7.Init.Prescaler = (uint32_t)timPrescaler;
        htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
        htim7.Init.Period = timPeriod;
        htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
        if (HAL_OK != (status = HAL_TIM_Base_Init(&htim7))) {
            // HAL error
            return 1;
        }
        sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
        sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
        if (HAL_OK != (status = HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig))) {
            // HAL error
            return 1;
        }

        uint8_t notify = 1;
        // Queue state update for webclients
        osMessageQueuePut(updateWebClientsQueueHandle, &notify, 0, 0);
        // All OK
        return 0;
    } else {
        // Period out of bounds
        return 1;
    }
}

/** @brief Heart beat task driven by TIM7 interrupt
  * \param[in/out] NULL
  */
void HeartbeatTask(void *argument)
{
    uint8_t cmdState = 0;
    uint8_t notify = 0;

    for (;;) {
        // Wait for heartbeat event from TIM7
        if (xQueueReceive(heartBeatQueueHandle, &notify, portMAX_DELAY) == pdPASS) {
            // Compete with setHeartbeatEnable
            if (osMutexAcquire(heartBeatMutex, osWaitForever) == osOK) {
                cmdState = getLEDCommandState();
                // Preserve green, yellow LED command, toggle red LED command
                cmdState = (cmdState ^ LED_RED_MASK);
                /* Send LED command */
                osMessageQueuePut(ledQueueHandle, &cmdState, 0, 0);
                // Release the mutex
                osMutexRelease(heartBeatMutex);
            }
        }
    }
}
