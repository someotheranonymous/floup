CC ?= cc
CFLAGS ?= -O2 -g -Wall -Wextra
BUILD = build
SOUND_SRC = src/game/sounds/vivmap.c src/game/sounds/vivdat.c

.PHONY: sounds clean
sounds: $(BUILD)/dump_sounds
	mkdir -p $(BUILD)/sounds
	$(BUILD)/dump_sounds $(BUILD)/sounds

# the original arrays, without their Saturn include
$(BUILD)/sound_data.inc: $(SOUND_SRC)
	mkdir -p $(BUILD)
	sed '/#include/d' $(SOUND_SRC) > $@

$(BUILD)/dump_sounds: tools/dump_sounds.c src/port/sndbank.c src/port/sndbank.h $(BUILD)/sound_data.inc
	$(CC) $(CFLAGS) -funsigned-char -I$(BUILD) tools/dump_sounds.c src/port/sndbank.c -o $@

clean:
	rm -rf $(BUILD)
