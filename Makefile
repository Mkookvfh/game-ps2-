EE_BIN = MueangIsara.elf

EE_OBJS = src/scene3d.o src/story.o src/save.o src/sound.o src/audsrv_irx.o

EE_INCS += -I$(GSKIT)/include -Isrc

EE_LDFLAGS += -L$(GSKIT)/lib

EE_LIBS += -lgskit -ldmakit -lpad -lmc -laudsrv -lm -lkernel

.PHONY: all clean

all: $(EE_BIN)

src/scene3d.o: src/text_layout.h src/thai_font.h

# audsrv.irx travels inside the ELF, so the game needs no extra file.
src/audsrv_irx.c: $(PS2SDK)/iop/irx/audsrv.irx
	$(PS2SDK)/bin/bin2c $< $@ audsrv_irx

clean:
	rm -f $(EE_BIN) $(EE_OBJS) src/audsrv_irx.c

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
