TARGET = firmware
BUILD_DIR = build

CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size

CUBE_DIR = Drivers/STM32CubeL4/Drivers
HAL_DIR = $(CUBE_DIR)/STM32L4xx_HAL_Driver
CMSIS_DEV = $(CUBE_DIR)/CMSIS/Device/ST/STM32L4xx
CMSIS_CORE = $(CUBE_DIR)/CMSIS/Include

# Core C and Assembly sources
C_SOURCES = \
src/main.c \
src/st7796s.c \
src/xpt2046.c \
src/pcr_ui.c \
$(shell find Middlewares/lvgl/src -name '*.c') \
$(CMSIS_DEV)/Source/Templates/system_stm32l4xx.c \
$(HAL_DIR)/Src/stm32l4xx_hal.c \
$(HAL_DIR)/Src/stm32l4xx_hal_cortex.c \
$(HAL_DIR)/Src/stm32l4xx_hal_rcc.c \
$(HAL_DIR)/Src/stm32l4xx_hal_rcc_ex.c \
$(HAL_DIR)/Src/stm32l4xx_hal_gpio.c \
$(HAL_DIR)/Src/stm32l4xx_hal_pwr.c \
$(HAL_DIR)/Src/stm32l4xx_hal_pwr_ex.c \
$(HAL_DIR)/Src/stm32l4xx_hal_spi.c \
$(HAL_DIR)/Src/stm32l4xx_hal_dma.c

ASM_SOURCES = src/startup_stm32l476xx.s

# Include paths and chip macros
INCLUDES = \
-Iinc \
-IMiddlewares/lvgl \
-I$(HAL_DIR)/Inc \
-I$(HAL_DIR)/Inc/Legacy \
-I$(CMSIS_DEV)/Include \
-I$(CMSIS_CORE)

DEFS = -DUSE_HAL_DRIVER -DSTM32L476xx -DLV_CONF_INCLUDE_SIMPLE

# Cortex-M4 with Hardware FPU flags
MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

CFLAGS = $(MCU) $(DEFS) $(INCLUDES) -O2 -g3 -Wall -ffunction-sections -fdata-sections
ASFLAGS = $(MCU) -g3
LDSCRIPT = ld/STM32L476RGTx_FLASH.ld
LDFLAGS = $(MCU) -specs=nano.specs -specs=nosys.specs -T$(LDSCRIPT) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.s | $(BUILD_DIR)
	$(CC) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary -S $< $@

$(BUILD_DIR):
	mkdir -p $@

flash: all
	openocd -f interface/stlink.cfg -f target/stm32l4x.cfg \
	  -c "program $(BUILD_DIR)/$(TARGET).elf verify reset exit"

clean:
	rm -rf $(BUILD_DIR) $(SIM_BUILD_DIR)

.PHONY: all flash clean

# LVGL Simulator Build

SIM_CC ?= gcc
SIM_BUILD_DIR = build_sim
SIM_TARGET = $(SIM_BUILD_DIR)/ui_sim

SIM_C_SOURCES = \
src/sim_main.c \
src/pcr_ui.c \
$(shell find Middlewares/lvgl/src -name '*.c')

SIM_INCLUDES = \
-Iinc \
-IMiddlewares/lvgl

SIM_DEFS = -DLV_CONF_INCLUDE_SIMPLE -DSIM_BUILD
SIM_CFLAGS = -O0 -g3 -Wall $(SIM_DEFS) $(SIM_INCLUDES) $(shell sdl2-config --cflags)
SIM_LDFLAGS = $(shell sdl2-config --libs) -lm -lpthread

SIM_OBJECTS = $(addprefix $(SIM_BUILD_DIR)/,$(notdir $(SIM_C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(SIM_C_SOURCES)))

$(SIM_BUILD_DIR)/%.o: %.c | $(SIM_BUILD_DIR)
	$(SIM_CC) -c $(SIM_CFLAGS) $< -o $@

$(SIM_TARGET): $(SIM_OBJECTS)
	$(SIM_CC) $(SIM_OBJECTS) $(SIM_LDFLAGS) -o $@

$(SIM_BUILD_DIR):
	mkdir -p $@

sim: $(SIM_TARGET)
	./$(SIM_TARGET)

.PHONY: sim
