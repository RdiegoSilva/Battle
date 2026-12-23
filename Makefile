EE_BIN = battle.elf
EE_OBJS = main.o
EE_INCS += -I$(GSKIT)/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit -lpad

all: $(EE_BIN)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

main.o: gfx.h menu.h fundo.h cenario.h personagem.h ia.h

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
