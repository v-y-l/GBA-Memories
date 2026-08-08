# Minimal GBA Makefile for devkitARM.
# Requires devkitPro/devkitARM and gba-tools (gbafix).

TARGET := ashe_room
SOURCES := main.cpp

DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM

CXX := $(DEVKITARM)/bin/arm-none-eabi-g++
OBJCOPY := $(DEVKITARM)/bin/arm-none-eabi-objcopy
GBAFIX := $(DEVKITPRO)/tools/bin/gbafix

CXXFLAGS := -O2 -Wall -Wextra -Wpedantic \
            -mcpu=arm7tdmi -mtune=arm7tdmi \
            -mthumb -mthumb-interwork \
            -ffreestanding -fno-exceptions -fno-rtti

LDFLAGS := -specs=gba.specs -mthumb -mthumb-interwork \
           -mcpu=arm7tdmi -Wl,-Map,$(TARGET).map

.PHONY: all clean check

all: check $(TARGET).gba

check:
	@test -x "$(CXX)" || (echo "ERROR: devkitARM not found at $(DEVKITARM)"; exit 1)
	@test -x "$(GBAFIX)" || (echo "ERROR: gbafix not found at $(GBAFIX)"; exit 1)

main.o: $(SOURCES)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET).elf: main.o
	$(CXX) main.o $(LDFLAGS) -o $@

$(TARGET).gba: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	$(GBAFIX) $@ -tASHE_ROOM -cASHR -m00
	@echo "Built $(TARGET).gba"

clean:
	rm -f main.o $(TARGET).elf $(TARGET).gba $(TARGET).map
