EE_BIN = MueangIsara.elf

EE_OBJS = src/scene3d.o src/story.o src/save.o

EE_INCS += -I$(GSKIT)/include -Isrc

EE_LDFLAGS += -L$(GSKIT)/lib

EE_LIBS += -lgskit -ldmakit -lpad -lmc -lm -lkernel

.PHONY: all clean

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
