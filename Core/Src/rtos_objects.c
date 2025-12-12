#include "rtos_objects.h"
#include "button_task.h"
#include "led_task.h"
#include "webapi_task.h"
#include "heartbeat_task.h"
#include "adc_task.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "queue.h"

// Queue we receive LED commands from
osMessageQueueId_t ledQueueHandle;
// Queue for button state change
osMessageQueueId_t btnUpdateQueueHandle;
// Queue for heartbeat
osMessageQueueId_t heartBeatQueueHandle;
// Queue for updating webClients
osMessageQueueId_t updateWebClientsQueueHandle;
// Queue for new adc measurements
osMessageQueueId_t adcQueueHandle;

// WebClient mutex
osMutexId_t webClientsMutex;
// Heartbeat mutex
osMutexId_t heartBeatMutex;

/** @brief Initialize RTOS objects
  */
void RTOS_Objects_Init(void)
{
    // Mutex for webClients access
	webClientsMutex = osMutexNew(NULL);

    // Mutex for Heartbeat
	heartBeatMutex = osMutexNew(NULL);

    // Queue for LED commands
    ledQueueHandle = osMessageQueueNew(16, sizeof(uint8_t), NULL);

    // Queue for button state change
    btnUpdateQueueHandle = osMessageQueueNew(5, sizeof(uint8_t), NULL);

    // Queue for heartbeat events
    heartBeatQueueHandle = osMessageQueueNew(5, sizeof(uint8_t), NULL);

    // Queue for updating webClients
    updateWebClientsQueueHandle = osMessageQueueNew(5, sizeof(uint8_t), NULL);

    // Queue for new adc measurements
    adcQueueHandle = xQueueCreate(5, sizeof(uint16_t));

    /* Tasks */
    const osThreadAttr_t led_attr = { .name="LEDTask", .stack_size=512, .priority=osPriorityNormal };
    ledTaskHandle = osThreadNew(LEDTask, NULL, &led_attr);

    const osThreadAttr_t button_attr = { .name="ButtonTask", .stack_size=512, .priority=osPriorityAboveNormal };
    buttonTaskHandle = osThreadNew(ButtonTask, NULL, &button_attr);

    const osThreadAttr_t webapi_attr = { .name="WebAPITask", .stack_size=2048, .priority=osPriorityAboveNormal };
    webapiTaskHandle = osThreadNew(WebAPITask, NULL, &webapi_attr);

    const osThreadAttr_t hb_attr = { .name="ADCTask", .stack_size=512, .priority=osPriorityNormal };
    ADCTaskHandle = osThreadNew(ADCTask, NULL, &hb_attr);

    const osThreadAttr_t adc_attr = { .name="HeartbeatTask", .stack_size=256, .priority=osPriorityNormal };
    heartbeatTaskHandle = osThreadNew(HeartbeatTask, NULL, &adc_attr);
}
