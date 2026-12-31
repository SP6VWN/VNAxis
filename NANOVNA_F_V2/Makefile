# SP6VWN VNA — DeepVNA 101 build.
CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size
DEFS    = -DDT_V2 -DDT_FV2 -DDT_SCALE2=3 -DDT_DEEPVNA -DSP6VWN_S21_INTERNAL -DSP6VWN_S21_CAL -DSP6VWN_INT3A -DSP6VWN_INT3B -DSP6VWN_CAL_STORAGE
LD      = link_deepvna.ld
CFLAGS  = -mcpu=cortex-m3 -mthumb -O2 -ffunction-sections -fdata-sections -fno-strict-aliasing \
          -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -std=gnu11 $(DEFS) -I. -I.. -I../vna_modules -I../FatFs
LDFLAGS = -T $(LD) -nostartfiles -Wl,--gc-sections -specs=nano.specs -specs=nosys.specs
SRCS    = dipstick.c hw.c rf_deepvna.c startup.c dt_fonts_x15.c ../vna_modules/dt_screens.c ../vna_modules/dt_gfx.c s21_math.c s21_scan.c s21_cal.c diag_disk.c ../FatFs/ff.c
VERSION = $(shell sed -n 's/^#define SP6VWN_FW_VERSION "\(.*\)"/\1/p' ../vna_modules/sp6vwn_version.h)
OUT     = build/VNAxis-$(VERSION)-DeepVNA101
OBJDIR  = build/obj
OBJS    = $(addprefix $(OBJDIR)/,$(notdir $(SRCS:.c=.o)))
DEPS    = $(wildcard *.h *.inc ../vna_modules/*.h ../FatFs/*.h) callsign.c ../vna_modules/dt_ui.c ../vna_modules/dt_analyzer.c ../vna_modules/dt_starter.c ../vna_modules/dt_qr.c Makefile
vpath %.c . ../vna_modules ../FatFs
.PHONY: all clean
all: $(OUT).bin
$(OBJDIR)/%.o: %.c $(DEPS)
	@mkdir -p $(OBJDIR)
	$(CC) $(filter-out -O2,$(CFLAGS)) $(if $(filter hw rf_deepvna startup,$*),-O2,-Os) -fstack-usage -c $< -o $@
$(OUT).elf: $(OBJS) $(LD)
	$(CC) -mcpu=cortex-m3 -mthumb $(LDFLAGS) -Wl,-Map=$(OUT).map -o $@ $(OBJS) -lm
$(OUT).bin: $(OUT).elf
	$(OBJCOPY) -O binary $< $@
	$(SIZE) $<
# Retain the qualified 260 KiB distribution limit.
	@test $$(wc -c < $@) -le 266240 || { echo "Image exceeds 260 KiB distribution limit"; rm -f $@; exit 1; }
clean:
	rm -rf build
