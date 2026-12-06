# Pocket Royale: Chaos Island - Nintendo 3DS C++ homebrew
# Requires devkitPro, devkitARM, libctru, citro3d and citro2d.
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. See https://devkitpro.org/wiki/Getting_Started")
endif
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment.")
endif

TARGET      := PocketRoyale
BUILD       := build
SOURCES     := source
INCLUDES    :=
CFLAGS      := -g -Wall -O2 -mword-relocations -ffunction-sections -fdata-sections
CFLAGS      += -D__3DS__
CXXFLAGS    := $(CFLAGS) -std=gnu++17
LDFLAGS     := -specs=3dsx.specs -g -Wl,-Map,$(TARGET).map
LIBS        := -lcitro2d -lcitro3d -lctru -lm
LIBDIRS     :=

.PHONY: all clean
all: $(TARGET).3dsx

include $(DEVKITARM)/base_rules

clean:
	@rm -fr $(BUILD) $(TARGET).3dsx $(TARGET).elf $(TARGET).smdh $(TARGET).map
