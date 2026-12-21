# Umihara Kawase Shun Second Edition (SLPS-02549) matching decompilation build

BASENAME   := slps_025.49
TARGET     := iso/SLPS_025.49
BUILD      := build
ELF        := $(BUILD)/$(BASENAME).elf
EXE        := $(BUILD)/SLPS_025.49
LD_SCRIPT  := $(BASENAME).ld

CROSS      := mips-linux-gnu-
AS         := $(CROSS)as
LD         := $(CROSS)ld
PYTHON     := python3

AS_FLAGS   := -EL -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -Iinclude
LD_FLAGS   := -EL --no-check-sections -nostdlib -T $(LD_SCRIPT) -T undefined_syms_auto.txt -T undefined_funcs_auto.txt -Map $(BUILD)/$(BASENAME).map

ifneq ($(wildcard libs.txt),)
# hand-written objects that are not part of a C file (libs.txt kind s)
LIB_S      := $(patsubst %,src/lib/asm/%.s,$(shell awk '$$2 == "s" {print $$1}' libs.txt))
else
LIB_S      := asm/lib/text.s
endif
# asm/lib/rodata.s exists only before `tools/libsplit.py rodata`
S_FILES    := asm/header.s $(LIB_S) $(wildcard asm/lib/rodata.s) asm/data/57864.data.s
C_FILES    := $(shell find src -name '*.c')
O_FILES    := $(patsubst %.s,$(BUILD)/%.o,$(S_FILES)) $(patsubst %.c,$(BUILD)/%.o,$(C_FILES))

.PHONY: all check clean progress
all: check

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(AS_FLAGS) -o $@ $<

$(BUILD)/src/%.o: src/%.c $(wildcard include/*.h) tools/maspsx.py tools/buildcfg.py
	$(PYTHON) tools/cc.py $< $@

$(LD_SCRIPT): tus.txt $(wildcard libs.txt) tools/mkld.py
	$(PYTHON) tools/mkld.py

$(ELF): $(O_FILES) $(LD_SCRIPT)
	$(LD) $(LD_FLAGS) -o $@ 2>&1 | grep -v "warning: .* has a LOAD segment" ; test -f $@

$(EXE): $(ELF)
	$(PYTHON) tools/elf2exe.py $< $(TARGET) $@

check: $(EXE)
	@$(PYTHON) tools/compare.py $(EXE) $(TARGET)

progress: $(ELF)
	@$(PYTHON) tools/progress.py $(ELF)

clean:
	rm -rf $(BUILD)
