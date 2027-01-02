PKG ?= pkg-config

TARGET = soulfu
# ENet (source/enet/, licence MIT) : le transport du jeu en ligne, compile a part du moteur
SRC = source/soulfu.c $(wildcard source/enet/*.c)
DEP = $(wildcard source/*.c source/*.h source/enet/*.c source/enet/*.h)
LDLIBS = -lm $(shell $(PKG) --libs sdl2 ogg libjpeg vorbis gl)
FLAGS =

debug: all
debug: FLAGS += -g -DDEVTOOL -rdynamic
.PHONY: debug

release: all
release: FLAGS += -DSDF_PATH="\"/usr/share/soulfu/datafile.sdf\""
.PHONY: release

# The engine reads and writes the same memory as bytes, shorts and floats, and counts on numbers that wrap
# around, so the compiler isn't allowed to suppose the opposite when it optimizes.  No vectors either, because
# they need floats at even addresses and the models don't have that.  "make OPT=-O0" to debug.
OPT = -O2 -fno-strict-aliasing -fwrapv -fno-tree-vectorize

all: $(TARGET) data
.PHONY: all

$(TARGET): $(DEP)
	$(CC) $(OPT) $(FLAGS) -o $@ -Isource $(SRC) $(LDLIBS)

# Serveur dédié (source/serveur.c) : le même moteur, sans OpenGL ni fenêtre.  "make serveur".
# Le jeu normal ne change pas : tout ce qui est propre au serveur est entre #ifdef SERVEUR.
SERVEUR_LIBS = -lm $(shell $(PKG) --libs sdl2 ogg libjpeg vorbis)
serveur: soulfu-serveur data
.PHONY: serveur

soulfu-serveur: $(DEP)
	$(CC) $(OPT) $(FLAGS) -DSERVEUR -o $@ -Isource $(SRC) $(SERVEUR_LIBS)

include common.mk
