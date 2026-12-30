# make          build the game: build/floupix
# make check    replay recorded games and compare them with the Saturn version
# make sounds   decode the sound effects to build/sounds/*.wav
CC ?= cc
CFLAGS ?= -O2 -g
BUILD = build
PREFIX = $(abspath $(BUILD))/libs
JOBS ?= $(shell nproc 2>/dev/null || echo 4)

# use the libraries in third_party; "make SYSTEM_LIBS=1" takes the system's
ifdef SYSTEM_LIBS
LIBS_READY =
PC = pkg-config
else
LIBS_READY = $(BUILD)/libs/.sdl $(BUILD)/libs/.vorbis
PC = PKG_CONFIG_PATH=$(PREFIX)/lib/pkgconfig pkg-config --static
endif
LIB_CFLAGS = $(shell $(PC) --cflags sdl3 vorbisfile)
LIB_LDFLAGS = $(shell $(PC) --libs sdl3 vorbisfile)

COMMON = -MMD -DFLOUPIX_NATIVE -fwrapv -fsigned-char -Isrc/port/include -Isrc/port
GAME_FLAGS = $(COMMON) -std=gnu89 -w
PORT_FLAGS = $(COMMON) -std=gnu11 -Wall -Wextra

GAME_SRC = $(wildcard src/game/*.c src/game/pic_view/*.c)
SOUND_SRC = src/game/sounds/vivmap.c src/game/sounds/vivdat.c
PORT_SRC = $(filter-out src/port/platform_sdl.c,$(wildcard src/port/*.c))
GAME_OBJ = $(GAME_SRC:%.c=$(BUILD)/%.o) $(SOUND_SRC:%.c=$(BUILD)/%.o)
PORT_OBJ = $(PORT_SRC:%.c=$(BUILD)/%.o)
SDL_OBJ = $(BUILD)/src/port/platform_sdl.o

.PHONY: all check sounds font clean distclean
all: $(BUILD)/floupix

$(BUILD)/floupix: $(GAME_OBJ) $(PORT_OBJ) $(SDL_OBJ)
	$(CC) $(CFLAGS) $^ $(LIB_LDFLAGS) -lm -o $@

$(SDL_OBJ): src/port/platform_sdl.c $(LIBS_READY)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(PORT_FLAGS) $(LIB_CFLAGS) -DFLOUPIX_DATADIR='"$(CURDIR)"' -c $< -o $@

$(BUILD)/src/port/%.o: src/port/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(PORT_FLAGS) -c $< -o $@

$(BUILD)/src/game/sounds/%.o: src/game/sounds/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(GAME_FLAGS) -c $< -o $@

$(BUILD)/src/game/%.o: src/game/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(GAME_FLAGS) -c $< -o $@

# ---- third party libraries, built once ----
CMAKE_FLAGS = -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$(PREFIX) -DCMAKE_INSTALL_LIBDIR=lib \
	-DBUILD_SHARED_LIBS=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5

define build_lib # name, extra cmake flags
	rm -rf $(BUILD)/libs/src/$(1)-*
	mkdir -p $(BUILD)/libs/src
	tar xzf third_party/$(1)-*.tar.gz -C $(BUILD)/libs/src
	cmake -S $(BUILD)/libs/src/$(1)-* -B $(BUILD)/libs/src/$(1)-build $(CMAKE_FLAGS) $(2) > $(BUILD)/libs/$(1).log
	cmake --build $(BUILD)/libs/src/$(1)-build --target install -j $(JOBS) >> $(BUILD)/libs/$(1).log
endef

$(BUILD)/libs/.sdl:
	$(call build_lib,SDL3,-DSDL_STATIC=ON -DSDL_SHARED=OFF -DSDL_TESTS=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_EXAMPLES=OFF)
	touch $@

$(BUILD)/libs/.vorbis:
	$(call build_lib,libogg,-DBUILD_TESTING=OFF -DINSTALL_DOCS=OFF)
	$(call build_lib,libvorbis,-DCMAKE_PREFIX_PATH=$(PREFIX))
	touch $@

# ---- tests ----
$(BUILD)/replay: tests/replay.c $(GAME_OBJ) $(PORT_OBJ)
	$(CC) $(CFLAGS) $(PORT_FLAGS) $^ -lm -o $@

$(BUILD)/test_platform: tests/platform.c src/port/platform_sdl.c $(GAME_OBJ) $(PORT_OBJ) $(LIBS_READY)
	$(CC) $(CFLAGS) $(PORT_FLAGS) $(LIB_CFLAGS) -DFLOUPIX_DATADIR='"$(CURDIR)"' $(filter %.o,$^) $< $(LIB_LDFLAGS) -lm -o $@

check: $(BUILD)/replay $(BUILD)/test_platform
	$(BUILD)/test_platform
	python3 tests/check.py $(BUILD)/replay

# ---- sound effects as WAV files ----
sounds: $(BUILD)/dump_sounds
	mkdir -p $(BUILD)/sounds
	$(BUILD)/dump_sounds $(BUILD)/sounds

# the original arrays, without their Saturn include
$(BUILD)/sound_data.inc: $(SOUND_SRC)
	mkdir -p $(BUILD)
	sed '/#include/d' $(SOUND_SRC) > $@

$(BUILD)/dump_sounds: tools/dump_sounds.c src/port/sndbank.c src/port/sndbank.h $(BUILD)/sound_data.inc
	$(CC) $(CFLAGS) -funsigned-char -I$(BUILD) tools/dump_sounds.c src/port/sndbank.c -o $@

# Only needed to regenerate src/port/sgl_font.c: make font SGL_LIB=path/to/LIBSGL.A
font:
	@test -n "$(SGL_LIB)" || { echo "usage: make font SGL_LIB=path/to/LIBSGL.A"; exit 1; }
	python3 tools/extract_font.py "$(SGL_LIB)" src/port/sgl_font.c

clean:
	rm -rf $(BUILD)/src $(BUILD)/floupix $(BUILD)/replay $(BUILD)/test_platform $(BUILD)/dump_sounds $(BUILD)/sound_data.inc $(BUILD)/sounds

distclean:
	rm -rf $(BUILD)

-include $(shell find $(BUILD)/src -name '*.d' 2>/dev/null)
