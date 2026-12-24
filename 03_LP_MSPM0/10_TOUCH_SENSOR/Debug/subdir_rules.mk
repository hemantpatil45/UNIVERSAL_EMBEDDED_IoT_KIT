################################################################################
# Automatically-generated file. Do not edit!
################################################################################

SHELL = cmd.exe

# Each subdirectory must supply rules for building sources it contributes
build-1370034422: ../10_TOUCH_SENSOR.syscfg
	@echo 'SysConfig - building file: "$<"'
	"C:/ti/sysconfig_1.28.0/sysconfig_cli.bat" -s "C:/ti/mspm0_sdk_2_12_00_08/.metadata/product.json" --script "D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR/10_TOUCH_SENSOR.syscfg" -o "." --compiler ticlang
	@echo 'Finished building: "$<"'
	@echo ' '

device_linker.cmd: build-1370034422 ../10_TOUCH_SENSOR.syscfg
device.opt: build-1370034422
device.cmd.genlibs: build-1370034422
ti_msp_dl_config.c: build-1370034422
ti_msp_dl_config.h: build-1370034422
Event.dot: build-1370034422

%.o: ./%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2050/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang.exe" -c @"device.opt"  -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O2 -I"D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR" -I"D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR/Debug" -I"C:/ti/mspm0_sdk_2_12_00_08/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_12_00_08/source" -g -Wall -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

startup_mspm0g350x_ticlang.o: C:/ti/mspm0_sdk_2_12_00_08/source/ti/devices/msp/m0p/startup_system_files/ticlang/startup_mspm0g350x_ticlang.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2050/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang.exe" -c @"device.opt"  -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O2 -I"D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR" -I"D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR/Debug" -I"C:/ti/mspm0_sdk_2_12_00_08/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_12_00_08/source" -g -Wall -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '

%.o: ../%.c $(GEN_OPTS) | $(GEN_FILES) $(GEN_MISC_FILES)
	@echo 'Arm Compiler - building file: "$<"'
	"C:/ti/ccs2050/ccs/tools/compiler/ti-cgt-armllvm_4.0.4.LTS/bin/tiarmclang.exe" -c @"device.opt"  -march=thumbv6m -mcpu=cortex-m0plus -mfloat-abi=soft -mlittle-endian -mthumb -O2 -I"D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR" -I"D:/Embedded_IoT_KIT/LP_MSPM0/10_TOUCH_SENSOR/Debug" -I"C:/ti/mspm0_sdk_2_12_00_08/source/third_party/CMSIS/Core/Include" -I"C:/ti/mspm0_sdk_2_12_00_08/source" -g -Wall -MMD -MP -MF"$(basename $(<F)).d_raw" -MT"$(@)"  $(GEN_OPTS__FLAG) -o"$@" "$<"
	@echo 'Finished building: "$<"'
	@echo ' '


