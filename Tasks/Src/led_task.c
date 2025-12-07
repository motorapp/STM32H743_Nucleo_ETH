#include "led_task.h"
#include "webapi_task.h"
#include "rtos_objects.h"
#include "stm32h7xx_nucleo.h" /* BSP_LED_* */
#include "stdbool.h"

// Task handle
osThreadId_t ledTaskHandle;

// LED command state
static volatile uint8_t g_LEDcmd = 0;

/** @brief Returns the LED command state
  * @return uint8_t g_LEDcmd - LED command state
  */
uint8_t getLEDCommandState(void) {
	return (uint8_t)g_LEDcmd;
}

/** @brief LEDTask - Receive LED commands from queue and set hardware
  * \param[in/out] void *argument - NULL
  */
void LEDTask(void *argument)
{
    (void)argument;
    uint8_t cmdState;
    uint8_t notify = 1;
    // Start up led state
    BSP_LED_Off(LED_GREEN);
    BSP_LED_Off(LED_YELLOW);
    BSP_LED_Off(LED_RED);
    for (;;) {
        if (osMessageQueueGet(ledQueueHandle, &cmdState, NULL, osWaitForever) == osOK) {
            // Keep global LED's cmd state updated
            g_LEDcmd = cmdState;
            /* Apply hardware LED changes here — LEDTask is the only task to do so */
            if (cmdState & LED_GREEN_MASK) BSP_LED_On(LED_GREEN); else BSP_LED_Off(LED_GREEN);
            if (cmdState & LED_YELLOW_MASK) BSP_LED_On(LED_YELLOW); else BSP_LED_Off(LED_YELLOW);
            if (cmdState & LED_RED_MASK)   BSP_LED_On(LED_RED);   else BSP_LED_Off(LED_RED);
            // Queue state update for webclients
            osMessageQueuePut(updateWebClientsQueueHandle, &notify, 0, 0);
        }
    }
}
