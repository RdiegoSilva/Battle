EE_BIN = battle.elf
# otimizacao; literais sem "f" viram float (double e emulado por software no PS2)
EE_CFLAGS += -O3 -ffast-math -fsingle-precision-constant
EE_OBJS = main.o
EE_INCS += -I$(GSKIT)/include
EE_LDFLAGS += -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit -lpad

all: $(EE_BIN)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

main.o: retratos.h gfx.h menu.h fundo.h cenario.h personagem.h modelo3d.h ia.h

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
