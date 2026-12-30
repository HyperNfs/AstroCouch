# make       builds both mods into bin/*.prx
# make test  checks the code on this device, no PS4 needed
TOOLS       ?= $(HOME)/ps4-tools
TOOLCHAIN   ?= $(TOOLS)/OpenOrbis/PS4Toolchain
CREATE_FSELF ?= $(TOOLS)/bin/create-fself
SDK         ?= $(TOOLS)/GoldHEN_Plugins_SDK
# Your own decrypted eboot of the game (1.04), never in this folder. Without it the tests leave out what looks at the game's code.
GAME        ?= $(wildcard $(TOOLS)/private/CUSA12392/eboot.elf)

MODS    := $(patsubst %.c,bin/%.prx,$(wildcard *.c))
CFLAGS  := --target=x86_64-pc-freebsd12-elf -march=btver2 -fPIC -funwind-tables -O2 -Wall -Wextra -Wno-missing-braces -Wno-missing-field-initializers -c \
           -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -isystem $(SDK)/include
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x -e _init --eh-frame-hdr -L$(TOOLCHAIN)/lib \
           -lSceLibcInternal -lkernel -lScePad -lSceUserService
# The test programs live outside shared storage, which cannot run programs.
TMP     := $(or $(TMPDIR),/tmp)
SAFE    := -fsanitize=address,undefined -fno-sanitize-recover

.PHONY: all test clean
.SECONDARY:
all: $(MODS)

$(SDK)/include/HDE64.h:
	git clone --depth 1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK $(SDK)

obj/%.o: %.c $(wildcard *.h) $(SDK)/include/HDE64.h
	@mkdir -p obj
	clang $(CFLAGS) -o $@ $<

obj/astro-novr.o: art/icon.png

obj/crtprx.o: $(SDK)/include/HDE64.h
	@mkdir -p obj
	clang $(CFLAGS) -w -o $@ $(SDK)/crt/crtprx.c

obj/HDE64.o: $(SDK)/include/HDE64.h
	@mkdir -p obj
	clang $(CFLAGS) -w -o $@ $(SDK)/source/HDE64.c

bin/astro-novr.prx: LDFLAGS += -lSceAudioIn

bin/%.prx: obj/%.o obj/crtprx.o obj/HDE64.o
	@mkdir -p bin
	ld.lld obj/crtprx.o obj/HDE64.o $< -o obj/$*.elf $(LDFLAGS)
	OO_PS4_TOOLCHAIN=$(TOOLCHAIN) $(CREATE_FSELF) -in=obj/$*.elf -out=obj/$*.oelf --lib=$@ --paid 0x3800000000000011

test: $(SDK)/include/HDE64.h
	clang -Wall -Wextra -g -I. $(SAFE) test/astro-camera.c -lm -o $(TMP)/astro-camera-test
	$(TMP)/astro-camera-test
	clang -Wall -Wextra -g -I. -isystem $(SDK)/include test/astro-novr.c $(SDK)/source/HDE64.c -lm -o $(TMP)/astro-novr-test
	$(TMP)/astro-novr-test $(GAME)
	clang -Wall -Wextra -g -I. $(SAFE) test/astro-coop.c -lm -o $(TMP)/astro-coop-test
	$(TMP)/astro-coop-test $(GAME)

clean:
	rm -rf obj bin
