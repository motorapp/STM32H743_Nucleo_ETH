################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Tasks/Src/button_task.c \
../Tasks/Src/heartbeat_task.c \
../Tasks/Src/led_task.c \
../Tasks/Src/webapi_task.c 

OBJS += \
./Tasks/Src/button_task.o \
./Tasks/Src/heartbeat_task.o \
./Tasks/Src/led_task.o \
./Tasks/Src/webapi_task.o 

C_DEPS += \
./Tasks/Src/button_task.d \
./Tasks/Src/heartbeat_task.d \
./Tasks/Src/led_task.d \
./Tasks/Src/webapi_task.d 


# Each subdirectory must supply rules for building sources it contributes
Tasks/Src/%.o Tasks/Src/%.su Tasks/Src/%.cyclo: ../Tasks/Src/%.c Tasks/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32H743xx -DUSE_PWR_LDO_SUPPLY -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I../LWIP/App -I../LWIP/Target -I../Middlewares/Third_Party/LwIP/src/include -I../Middlewares/Third_Party/LwIP/system -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Drivers/BSP/Components/lan8742 -I../Middlewares/Third_Party/LwIP/src/include/netif/ppp -I../Middlewares/Third_Party/LwIP/system/arch -I../Middlewares/Third_Party/LwIP/src/include/compat/posix -I../Middlewares/Third_Party/LwIP/src/include/lwip -I../Middlewares/Third_Party/LwIP/src/include/compat/posix/arpa -I../Middlewares/Third_Party/LwIP/src/include/lwip/priv -I../Middlewares/Third_Party/LwIP/src/include/lwip/prot -I../Middlewares/Third_Party/LwIP/src/include/lwip/apps -I../Middlewares/Third_Party/LwIP/src/include/compat/posix/sys -I../Middlewares/Third_Party/LwIP/src/include/compat/posix/net -I../Middlewares/Third_Party/LwIP/src/include/netif -I../Middlewares/Third_Party/LwIP/src/include/compat/stdc -I"../Tasks/Inc" -I../Drivers/BSP/STM32H7xx_Nucleo -I"../Middlewares/Third_Party/JSMN/Include" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Tasks-2f-Src

clean-Tasks-2f-Src:
	-$(RM) ./Tasks/Src/button_task.cyclo ./Tasks/Src/button_task.d ./Tasks/Src/button_task.o ./Tasks/Src/button_task.su ./Tasks/Src/heartbeat_task.cyclo ./Tasks/Src/heartbeat_task.d ./Tasks/Src/heartbeat_task.o ./Tasks/Src/heartbeat_task.su ./Tasks/Src/led_task.cyclo ./Tasks/Src/led_task.d ./Tasks/Src/led_task.o ./Tasks/Src/led_task.su ./Tasks/Src/webapi_task.cyclo ./Tasks/Src/webapi_task.d ./Tasks/Src/webapi_task.o ./Tasks/Src/webapi_task.su

.PHONY: clean-Tasks-2f-Src

