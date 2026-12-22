# The sequencer and voice manager of libsnd, with the hardware part in this directory instead of these files:
SOUND_LIB_REPLACED := ssinit ssstart sstickmode ssserialattr ssserialvol ssmvol ssvabtransbodypartly \
                      ssvabtranscompleted vm_flush vm_init vm_noiseon vm_noiseoff
SOUND_LIB_SRC := $(filter-out $(SOUND_LIB_REPLACED:%=lib/libsnd/%.c), \
                 $(patsubst $(ROOT)/src/%,%,$(sort $(wildcard $(ROOT)/src/lib/libsnd/*.c)))) \
                 lib/libspu/spunote2pitch.c
EXTRA_O += $(SOUND_LIB_SRC:%.c=$(OBJ)/game/%.o)

# these files use the private headers of the library
$(OBJ)/game/lib/%.o: GAME_CFLAGS += -I$(ROOT)/src/lib
$(OBJ)/port/sound/%.o: PORT_CFLAGS += -I$(ROOT)/src/lib
