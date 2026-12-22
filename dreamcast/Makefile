# Umihara Kawase Shun Second Edition for the Dreamcast (KallistiOS)
#
#   make -C dreamcast IMAGE="/path/to/your disc image.bin"
#
# Needs a shell with the environment of KallistiOS (source environ.sh). The disc image is that of your own copy of
# the PlayStation game; everything made from it stays in build/dc.

ifeq ($(KOS_BASE),)
$(error KallistiOS is not set up: source its environ.sh first)
endif

ROOT    := ..
OUT     := $(ROOT)/build/dc
PYTHON  := python3
IMAGE   ?=
ELF     := $(OUT)/umihara.elf
BIN     := $(OUT)/umihara.bin
CDI     := $(OUT)/umihara.cdi
EXE     := $(OUT)/files/SLPS_025.49

# The shared code of the game. A file under dreamcast/src with the same place and name replaces one of src.
PORT_C  := $(sort $(patsubst $(ROOT)/dreamcast/src/%,%,$(shell find $(ROOT)/dreamcast/src -name '*.c')))
GAME_C  := $(sort $(patsubst $(ROOT)/src/%,%,$(shell find $(ROOT)/src -name '*.c' -not -path '*/lib/*')))
GAME_C  := $(filter-out $(PORT_C),$(GAME_C))

PORT_O  := $(PORT_C:%.c=$(OUT)/port/%.o)
GAME_O  := $(GAME_C:%.c=$(OUT)/game/%.o)
# further files and their flags: the sound driver of the port
-include src/sound/files.mk
OBJS    := $(PORT_O) $(GAME_O) $(EXTRA_O) $(OUT)/data.o

INCLUDE := -I$(ROOT)/dreamcast/include -I$(ROOT)/include -I$(ROOT)/src
# the dialect of the original compiler, with its rules for overflow and aliasing
GAME_CFLAGS := -O2 -std=gnu89 -fcommon -fno-strict-aliasing -fwrapv -fsigned-char -fno-builtin -fno-aggressive-loop-optimizations \
               -fno-delete-null-pointer-checks -DDREAMCAST -Dmain=GameMain -w $(INCLUDE)
PORT_CFLAGS := -O2 -std=gnu11 -fcommon -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter -DDREAMCAST $(INCLUDE)

# PROFILE=1: times and counters of the renderer in gGfxStats
ifneq ($(PROFILE),)
PORT_CFLAGS += -DPROFILE
endif

.PHONY: all elf clean
all: $(CDI)
elf: $(ELF)

$(OUT)/game/%.o: $(ROOT)/src/%.c
	@mkdir -p $(dir $@)
	kos-cc $(GAME_CFLAGS) -MMD -MP -c $< -o $@

$(OUT)/port/%.o: src/%.c
	@mkdir -p $(dir $@)
	kos-cc $(PORT_CFLAGS) -MMD -MP -c $< -o $@

ifneq ($(IMAGE),)
$(EXE): tools/extract.py tools/xa_tracks.py
	rm -rf $(OUT)/files
	$(PYTHON) tools/extract.py "$(IMAGE)" $(OUT)/files.new
	$(PYTHON) tools/xa_tracks.py $(OUT)/files.new
	mv $(OUT)/files.new $(OUT)/files
endif

$(OUT)/data.s: tools/mkdata.py data_layout.txt $(EXE)
	$(PYTHON) tools/mkdata.py $(EXE) $@

$(OUT)/data.o: $(OUT)/data.s
	kos-as $< -o $@

$(ELF): $(OBJS)
	kos-cc -o $@ $(OBJS) $(LIBS) -Wl,-Map,$(OUT)/umihara.map

$(BIN): $(ELF)
	$(KOS_OBJCOPY) -R .stack -O binary $< $@

$(CDI): $(BIN) tools/mkcdi.py $(EXE)
	$(PYTHON) tools/mkcdi.py $(BIN) $(OUT)/files/cd $@

clean:
	rm -rf $(OUT)

-include $(shell find $(OUT) -name '*.d' 2>/dev/null)
