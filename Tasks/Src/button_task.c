#include "button_task.h"
#include "rtos_objects.h"
#include "led_task.h"
#include "main.h"
#include "cmsis_os.h"
#include "stm32h7xx_hal.h"
#include "queue.h"

// Button task handle
osThreadId_t buttonTaskHandle;

// Button state variable
static volatile bool g_buttonState = false;

/** @brief Button change of state interrupt - Send event to ButtonTask via queue
  * \param[in] uint16_t GPIO_Pin - GPIO pin that caused the interrupt
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    uint8_t notify = 1;
	// Check which pin the interrupt is for
    if (GPIO_PIN_13 == GPIO_Pin) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        // Notify buttonTask that button has changed state
        xQueueSendFromISR(btnUpdateQueueHandle, &notify, &xHigherPriorityTaskWoken);
        // Yield to higher priority task
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}

/** @brief Returns the button state
  * @return Button state 0 = Released, 1 = Pressed
  */
bool getButtonState(void) {
	return g_buttonState;
}

/** @brief ButtonTask - Receive button state change events from ISR, set green LED via queue according to button state
  * \param[in/out] void *argument - NULL
  */
void ButtonTask(void *argument)
{
    uint8_t notify = 1;
    for (;;) {
        // Wait for button state change
        if (osMessageQueueGet(btnUpdateQueueHandle, &notify, NULL, osWaitForever) == osOK) {
            // Read hardware state *after* notification
            g_buttonState = (bool)BSP_PB_GetState(BUTTON_USER);
            // Get LED command state
            uint8_t cmdState = getLEDCommandState();
            // Clear the Green bit from the old state (cmdState & (~LED_GREEN_MASK))
            // OR it with the new Green state (g_buttonState ? LED_GREEN_MASK : 0)
            uint8_t cmdNew = (cmdState & (~LED_GREEN_MASK)) | (g_buttonState ? LED_GREEN_MASK : 0);
            // Send LED command ONLY if state changed (Efficiency)
            if (cmdState != cmdNew) {
                osMessageQueuePut(ledQueueHandle, &cmdNew, 0, 0);
            }
        }
    }
}
