CC      ?= gcc
CFLAGS  ?= -O2 -std=c11 -Wall -Wextra
LDLIBS  := -lm

# Optional X11 window + ALSA audio if the development files are present.
ifeq ($(shell test -f /usr/include/X11/Xlib.h && echo yes),yes)
CFLAGS  += -DHAVE_X11
LDLIBS  += -lX11
endif
ifeq ($(shell test -f /usr/include/alsa/asoundlib.h && echo yes),yes)
CFLAGS  += -DHAVE_ALSA
LDLIBS  += -lasound
endif
ifeq ($(shell test -f /usr/include/zlib.h && echo yes),yes)
CFLAGS  += -DHAVE_ZLIB
LDLIBS  += -lz
endif

c64: c64.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

# Headless evidence run: answer the trainer, start the game, take off,
# turn around, fly left to the buildings/hostages, land and take off again.
demo: c64
	mkdir -p evidence
	./c64 --headless --frames 2600 \
	  --script "30:key=y;90:key=y;150:key=y;210:key=y;400:joy1=fire;415:joy1=none;500:joy1=up;700:joy1=none;750:joy1=fire;830:joy1=none;900:joy1=left;1500:joy1=left+down;1800:joy1=down;2000:joy1=none;2100:joy1=fire;2115:joy1=none;2200:joy1=up+right;2500:joy1=none" \
	  --shots 10,100,300,650,900,1400,1800,2200,2600 \
	  --shot-prefix evidence/shot_ \
	  --wav evidence/choplifter.wav --dump-state

clean:
	rm -f c64

.PHONY: demo clean
