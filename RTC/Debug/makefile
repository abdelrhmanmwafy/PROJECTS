################################################################################
# Automatically-generated file. Do not edit!
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include MCAL/TWI/subdir.mk
-include MCAL/TIMER/subdir.mk
-include MCAL/DIO/subdir.mk
-include HAL/RTC/subdir.mk
-include HAL/EEPROM/subdir.mk
-include HAL/CLCD/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
LSS += \
FINAL_CLOCK_RTC.lss \

FLASH_IMAGE += \
FINAL_CLOCK_RTC.hex \

SIZEDUMMY += \
sizedummy \


# All Target
all: FINAL_CLOCK_RTC.elf secondary-outputs

# Tool invocations
FINAL_CLOCK_RTC.elf: $(OBJS) $(USER_OBJS)
	@echo 'Building target: $@'
	@echo 'Invoking: AVR C Linker'
	avr-gcc -Wl,-Map,FINAL_CLOCK_RTC.map -mmcu=atmega32 -o "FINAL_CLOCK_RTC.elf" $(OBJS) $(USER_OBJS) $(LIBS)
	@echo 'Finished building target: $@'
	@echo ' '

FINAL_CLOCK_RTC.lss: FINAL_CLOCK_RTC.elf
	@echo 'Invoking: AVR Create Extended Listing'
	-avr-objdump -h -S FINAL_CLOCK_RTC.elf  >"FINAL_CLOCK_RTC.lss"
	@echo 'Finished building: $@'
	@echo ' '

FINAL_CLOCK_RTC.hex: FINAL_CLOCK_RTC.elf
	@echo 'Create Flash image (ihex format)'
	-avr-objcopy -R .eeprom -R .fuse -R .lock -R .signature -O ihex FINAL_CLOCK_RTC.elf  "FINAL_CLOCK_RTC.hex"
	@echo 'Finished building: $@'
	@echo ' '

sizedummy: FINAL_CLOCK_RTC.elf
	@echo 'Invoking: Print Size'
	-avr-size --format=avr --mcu=atmega32 FINAL_CLOCK_RTC.elf
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) $(FLASH_IMAGE)$(ELFS)$(OBJS)$(ASM_DEPS)$(S_DEPS)$(SIZEDUMMY)$(S_UPPER_DEPS)$(LSS)$(C_DEPS) FINAL_CLOCK_RTC.elf
	-@echo ' '

secondary-outputs: $(LSS) $(FLASH_IMAGE) $(SIZEDUMMY)

.PHONY: all clean dependents
.SECONDARY:

-include ../makefile.targets
