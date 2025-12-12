#include "adc_task.h"
#include "rtos_objects.h"
#include "main.h"
#include "cmsis_os.h" // Kept for osThreadId_t, but switching queue ops to native FreeRTOS
#include "stm32h7xx_hal.h"
#include "queue.h"    // Native FreeRTOS queue header

// Definition of ADC conversions data table size
// MUST be 2 for circular buffer half/full callbacks
#define ADC_CONVERTED_DATA_BUFFER_SIZE   ((uint32_t) 1)

// Use TIM structure defined in main.c
extern TIM_HandleTypeDef htim4;

// Use ADC handle defined in main.c
extern ADC_HandleTypeDef hadc3;

// ADC task handle (CMSIS V1 style)
osThreadId_t ADCTaskHandle;

// ADC converted data buffer (MUST be 32-byte aligned for D-Cache)
ALIGN_32BYTES (static uint16_t aADCxConvertedData[ADC_CONVERTED_DATA_BUFFER_SIZE]) __attribute__((section(".DMABufferSection")));

// ADC enable flag
uint8_t g_ADCEnable = 0;

// System temperature acquired through ADC
float g_SysTemp = 0.0;

/** @brief Returns silicon temperature
  * @return Returns silicon temperature in degrees celsius
  */
float getSystemTemperature(void) {
    return g_SysTemp;
}

/**
  * @brief  Conversion Half Complete callback in non-blocking mode (ISR Context)
  * @param  hadc: ADC handle
  * @retval None
  */
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
}

/**
  * @brief  Conversion Complete callback in non-blocking mode (ISR Context)
  * @param  hadc: ADC handle
  * @retval None
  */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
  if(hadc->Instance == ADC3)
  {
      uint16_t adc_raw = aADCxConvertedData[0]; // Rank 1 ADC_CHANNEL_TEMPSENSOR
      BaseType_t xHigherPriorityTaskWoken = pdFALSE;
      // Send the temp and vrefint adc raw data to ADCTask
      if (adcQueueHandle != NULL) {
          xQueueSendFromISR(adcQueueHandle, &adc_raw, &xHigherPriorityTaskWoken);
      }
      // Yield to higher priority task if one was woken up
      portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}

/** @brief Set the ADC enable state
  * \param[in] enable - 0 = Disable, 1 = Enable
  * @return Success = 0, Fail = 1
  */
int setADCEnable(uint8_t enable) {
    if (g_ADCEnable == enable) {
        return 0; // Nothing to do
    }
    // Set g_ADCEnable state
    g_ADCEnable = enable;
    if (enable) {
        if (HAL_OK == HAL_TIM_Base_Stop(&htim4)) {
            if (HAL_OK == HAL_ADC_Stop_DMA(&hadc3)) {
                if (HAL_OK == HAL_ADCEx_Calibration_Start(&hadc3, ADC_CALIB_OFFSET_LINEARITY, ADC_SINGLE_ENDED)) {
                    // Start ADC DMA (circular mode assumed)
                    if (HAL_OK == HAL_ADC_Start_DMA(&hadc3, (uint32_t *)aADCxConvertedData, ADC_CONVERTED_DATA_BUFFER_SIZE)) {
                        // Start the Timer in Interrupt mode (used as the trigger source for ADC conversion)
                        if (HAL_OK == HAL_TIM_Base_Start(&htim4)) {
                            return 0; // Success
                        }
                    }
                }
            }
        }
        // If we reach here, a HAL error occurred
        return 1;
    }
    else {
        // Stop timer IT and ADC DMA
        HAL_TIM_Base_Stop(&htim4);
        HAL_ADC_Stop_DMA(&hadc3);
        return 0;
    }
}

/** @brief ADCTask - Waits for ADC values in the FreeRTOS queue
  * \param[in/out] argument - NULL
  */
void ADCTask(void *argument)
{
    uint16_t temp_raw;
    float sysTemp = 0.0;
    uint8_t notify = 1;
    for (;;)
    {
        if (xQueueReceive(adcQueueHandle, &temp_raw, portMAX_DELAY) == pdPASS)
        {
            // Calculate system temperature from factory provided calibration values
            sysTemp = (float)(temp_raw - *TEMPSENSOR_CAL1_ADDR) *
                             (TEMPSENSOR_CAL2_TEMP - TEMPSENSOR_CAL1_TEMP) /
                             (float)(*TEMPSENSOR_CAL2_ADDR - *TEMPSENSOR_CAL1_ADDR) +
                              TEMPSENSOR_CAL1_TEMP;
            // Has system temperature changed?
            if (g_SysTemp != sysTemp) {
                // Update g_SysTemp
                g_SysTemp = sysTemp;
                // Queue state update for webclients
                osMessageQueuePut(updateWebClientsQueueHandle, &notify, 0, 0);
            }
        }
    }
}
