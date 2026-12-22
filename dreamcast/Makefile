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
HOSTCC  ?= cc
IMAGE   ?=
ELF     := $(OUT)/umihara.elf
BIN     := $(OUT)/umihara.bin
CDI     := $(OUT)/umihara.cdi
WARM    := $(OUT)/WARM.DAT
EXE     := $(OUT)/files/SLPS_025.49

# LANGUAGE=en: menus and pictures in English. LANGUAGE=ja: the texts of the original
LANGUAGE ?= en
ifeq ($(filter $(LANGUAGE),en ja),)
$(error LANGUAGE has to be en or ja)
endif

# The shared code of the game. A file under dreamcast/src with the same place and name replaces one of src.
# In the English version a file under dreamcast/en/src or dreamcast/en/include goes before both.
PORT_C  := $(sort $(patsubst $(ROOT)/dreamcast/src/%,%,$(shell find $(ROOT)/dreamcast/src -name '*.c')))
GAME_C  := $(sort $(patsubst $(ROOT)/src/%,%,$(shell find $(ROOT)/src -name '*.c' -not -path '*/lib/*')))
GAME_C  := $(filter-out $(PORT_C),$(GAME_C))
ifeq ($(LANGUAGE),en)
OBJ     := $(OUT)/en/obj
EN_C    := $(sort $(patsubst en/src/%,%,$(shell find en/src -name '*.c')))
PORT_C  := $(filter-out $(EN_C),$(PORT_C))
GAME_C  := $(filter-out $(EN_C),$(GAME_C))
else
OBJ     := $(OUT)
endif

PORT_O  := $(PORT_C:%.c=$(OBJ)/port/%.o)
GAME_O  := $(GAME_C:%.c=$(OBJ)/game/%.o)
EN_O    := $(EN_C:%.c=$(OBJ)/en/%.o)
# further files and their flags: the sound driver of the port
-include src/sound/files.mk
OBJS    := $(PORT_O) $(GAME_O) $(EN_O) $(EXTRA_O) $(OUT)/data.o $(OUT)/vmu_art.o

INCLUDE := -I$(ROOT)/dreamcast/include -I$(ROOT)/include -I$(ROOT)/src
ifeq ($(LANGUAGE),en)
INCLUDE := -DENGLISH -I$(ROOT)/dreamcast/en/include $(INCLUDE)
endif
# the dialect of the original compiler, with its rules for overflow and aliasing
GAME_CFLAGS := -O2 -std=gnu89 -fcommon -fno-strict-aliasing -fwrapv -fsigned-char -fno-builtin -fno-aggressive-loop-optimizations \
               -fno-delete-null-pointer-checks -DDREAMCAST -Dmain=GameMain -w $(INCLUDE)
PORT_CFLAGS := -O2 -std=gnu11 -fcommon -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter -DDREAMCAST $(INCLUDE)

# PROFILE=1: times and counters of the renderer in gGfxStats
ifneq ($(PROFILE),)
PORT_CFLAGS += -DPROFILE
endif

ifeq ($(LANGUAGE),en)
# the English pictures lie over the files of the disc; en.done is written when all are there
EN_DATA   := $(OUT)/en/en.done
CDI_DATA  += $(EN_DATA)
CDI_FLAGS += --overlay $(OUT)/en/cd
HD_FLAGS  += --overlay $(OUT)/en/cd --lettering $(OUT)/en/hd
endif

# HD=0: only the original pictures. Otherwise those of tools/enhance_list.txt are also there in double resolution
HD      ?= 1
HD_DIR  := $(OUT)/hd
HD_DATA := $(HD_DIR)/HD.DAT $(HD_DIR)/HD.IDX
HD_TOOL := $(OUT)/hdtool
ifneq ($(HD),0)
CDI_DATA += $(HD_DATA)
CDI_FLAGS += $(HD_DATA:%=--file %)
endif
# flags that are different from the last time make the image and the pictures new, another language also the program
CDI_STATE := $(OUT)/cdi.flags
HD_STATE  := $(OUT)/hd.flags
ELF_STATE := $(OUT)/elf.flags

.PHONY: all elf hd clean FORCE
all: $(CDI)
elf: $(ELF)
hd: $(HD_DATA)

$(OBJ)/game/%.o: $(ROOT)/src/%.c
	@mkdir -p $(dir $@)
	kos-cc $(GAME_CFLAGS) -MMD -MP -c $< -o $@

$(OBJ)/port/%.o: src/%.c
	@mkdir -p $(dir $@)
	kos-cc $(PORT_CFLAGS) -MMD -MP -c $< -o $@

$(OBJ)/en/%.o: en/src/%.c
	@mkdir -p $(dir $@)
	kos-cc $(filter-out -w,$(GAME_CFLAGS)) -Wall -Wextra -Wno-unused-parameter -MMD -MP -c $< -o $@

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

$(EN_DATA): tools/localize.py $(wildcard en/art/*) $(EXE)
	rm -rf $(OUT)/en/cd $(OUT)/en/hd
	$(PYTHON) tools/localize.py $(OUT)/files $(OUT)/en
	@touch $@

$(CDI_STATE): FORCE
	@mkdir -p $(OUT)
	@echo '$(CDI_FLAGS)' | cmp -s - $@ || echo '$(CDI_FLAGS)' > $@

$(HD_STATE): FORCE
	@mkdir -p $(OUT)
	@echo '$(HD_FLAGS)' | cmp -s - $@ || echo '$(HD_FLAGS)' > $@

$(ELF_STATE): FORCE
	@mkdir -p $(OUT)
	@echo '$(LANGUAGE)' | cmp -s - $@ || echo '$(LANGUAGE)' > $@

# the pictures for the display of the VMU
$(OUT)/vmu_art.c: tools/vmu_art.py $(EXE)
	$(PYTHON) tools/vmu_art.py $(OUT)/files $@

$(OUT)/vmu_art.o: $(OUT)/vmu_art.c
	kos-cc $(PORT_CFLAGS) -MMD -MP -c $< -o $@

$(ELF): $(OBJS) $(ELF_STATE)
	kos-cc -o $@ $(OBJS) $(LIBS) -Wl,-Map,$(OUT)/umihara.map

$(WARM): $(ELF) tools/warmup.py
	$(PYTHON) tools/warmup.py $(ELF) $(OUT)/umihara.map $@

$(BIN): $(ELF)
	$(KOS_OBJCOPY) -R .stack -O binary $< $@

# The results of slow steps stay in $(HD_DIR)/cache. -ffp-contract=off: the same numbers on every computer
$(HD_TOOL): tools/hdtool.c
	@mkdir -p $(OUT)
	$(HOSTCC) -O2 -std=gnu11 -ffp-contract=off -Wall -Wextra $< -o $@

$(HD_DIR)/HD.DAT: tools/enhance.py tools/hdpictures.py tools/enhance_list.txt $(wildcard tools/waifu2x/*) $(HD_TOOL) $(EXE) \
                  $(EN_DATA) $(HD_STATE)
	$(PYTHON) tools/enhance.py $(OUT)/files $(HD_DIR) --tool $(HD_TOOL) $(HD_FLAGS)

$(HD_DIR)/HD.IDX: $(HD_DIR)/HD.DAT

$(CDI): $(BIN) $(WARM) tools/mkcdi.py $(EXE) $(CDI_DATA) $(CDI_STATE)
	$(PYTHON) tools/mkcdi.py $(BIN) $(OUT)/files/cd $@ --file $(WARM) $(CDI_FLAGS)

clean:
	rm -rf $(OUT)

-include $(shell find $(OUT) -name '*.d' 2>/dev/null)
