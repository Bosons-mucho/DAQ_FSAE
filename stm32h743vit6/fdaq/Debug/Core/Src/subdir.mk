################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/dashboard.c \
../Core/Src/gt911.c \
../Core/Src/lt7580_gui_vendor.c \
../Core/Src/lt7580_port.c \
../Core/Src/lt7580_vendor.c \
../Core/Src/main.c \
../Core/Src/stm32h7xx_hal_msp.c \
../Core/Src/stm32h7xx_it.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_monitor.c \
../Core/Src/system_stm32h7xx.c 

OBJS += \
./Core/Src/dashboard.o \
./Core/Src/gt911.o \
./Core/Src/lt7580_gui_vendor.o \
./Core/Src/lt7580_port.o \
./Core/Src/lt7580_vendor.o \
./Core/Src/main.o \
./Core/Src/stm32h7xx_hal_msp.o \
./Core/Src/stm32h7xx_it.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_monitor.o \
./Core/Src/system_stm32h7xx.o 

C_DEPS += \
./Core/Src/dashboard.d \
./Core/Src/gt911.d \
./Core/Src/lt7580_gui_vendor.d \
./Core/Src/lt7580_port.d \
./Core/Src/lt7580_vendor.d \
./Core/Src/main.d \
./Core/Src/stm32h7xx_hal_msp.d \
./Core/Src/stm32h7xx_it.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_monitor.d \
./Core/Src/system_stm32h7xx.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m7 -std=gnu11 -g3 -DDEBUG -DUSE_PWR_LDO_SUPPLY -DUSE_HAL_DRIVER -DSTM32H743xx -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I../FATFS/Target -I../FATFS/App -I../Middlewares/Third_Party/FatFs/src -I../USB_DEVICE/App -I../USB_DEVICE/Target -I../Middlewares/ST/STM32_USB_Device_Library/Core/Inc -I../Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/dashboard.cyclo ./Core/Src/dashboard.d ./Core/Src/dashboard.o ./Core/Src/dashboard.su ./Core/Src/gt911.cyclo ./Core/Src/gt911.d ./Core/Src/gt911.o ./Core/Src/gt911.su ./Core/Src/lt7580_gui_vendor.cyclo ./Core/Src/lt7580_gui_vendor.d ./Core/Src/lt7580_gui_vendor.o ./Core/Src/lt7580_gui_vendor.su ./Core/Src/lt7580_port.cyclo ./Core/Src/lt7580_port.d ./Core/Src/lt7580_port.o ./Core/Src/lt7580_port.su ./Core/Src/lt7580_vendor.cyclo ./Core/Src/lt7580_vendor.d ./Core/Src/lt7580_vendor.o ./Core/Src/lt7580_vendor.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/stm32h7xx_hal_msp.cyclo ./Core/Src/stm32h7xx_hal_msp.d ./Core/Src/stm32h7xx_hal_msp.o ./Core/Src/stm32h7xx_hal_msp.su ./Core/Src/stm32h7xx_it.cyclo ./Core/Src/stm32h7xx_it.d ./Core/Src/stm32h7xx_it.o ./Core/Src/stm32h7xx_it.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_monitor.cyclo ./Core/Src/system_monitor.d ./Core/Src/system_monitor.o ./Core/Src/system_monitor.su ./Core/Src/system_stm32h7xx.cyclo ./Core/Src/system_stm32h7xx.d ./Core/Src/system_stm32h7xx.o ./Core/Src/system_stm32h7xx.su

.PHONY: clean-Core-2f-Src

