# Floupix Ping-Pong

A native SDL3 version of Floupix Ping-Pong, the Sega Saturn game for up to 12
players. It runs the original game code; only Sega's SGL library is replaced.
The result was compared with the Saturn version, frame by frame.

## Build and run

    make
    build/floupix

This needs a C and C++ compiler, make, cmake, pkg-config and, on Linux, the
development packages of your display and sound systems (X11 or Wayland, ALSA,
PulseAudio or PipeWire). SDL3, libogg and libvorbis are built from the archives
in `third_party`; `make SYSTEM_LIBS=1` uses the system's instead.

    build/floupix [--fullscreen] [--scale N] [--fast-load] [--show-input]
                  [--controls FILE]

F11 switches to full screen, Escape quits. `--fast-load` skips the pauses of the
Saturn's CD drive. `--show-input` prints the keys and buttons the game receives.

## Players

A pad or a set of keys joins as the next player the first time one of its
buttons is pressed, up to 12. An unplugged pad keeps its place. Only the first
seven can use the options menu, as on the Saturn.

| Saturn     | Pad                 | Keys 1  | Keys 2               | Keys 3  |
|------------|---------------------|---------|----------------------|---------|
| directions | cross or left stick | W A S D | arrows               | T F G H |
| A          | left (X)            | J       | keypad 1, right Ctrl | C       |
| B          | bottom (A)          | K       | keypad 2, right Shift | V      |
| C          | right (B)           | L       | keypad 3             | B       |
| X          | left shoulder       | U       | keypad 4             | 5       |
| Y          | right shoulder      | I       | keypad 5             | 6       |
| Z          | top (Y)             | O       | keypad 6             | N       |
| L          | left trigger        | Q       | keypad 7             | R       |
| R          | right trigger       | E       | keypad 9             | Y       |
| Start      | Start               | Return  | keypad Enter         | 7       |

In a match: A jumps, B uses a bonus, Z goes back to your side, L pauses. Letters
in brackets are those of an Xbox pad.

The keys are set in `controls.txt`, which explains how to change them and add
players; `--controls` reads another file. Keys are named after their place on a
US keyboard: W A S D is Z Q S D on a French one, Q is A.

## Compared with the Saturn

Runs at 50 Hz and 320x240 like the original PAL release. `make check` replays
six recorded games and compares each frame with the Saturn version (random
numbers and picture). The logic never differs. The pictures only do:

- for a single frame, when the Saturn changes a text while the screen is drawn;
- by two stray pixels in the help picture.

These come from the original and were kept:

- options are not saved: the game tests the backup memory's answer backwards;
- pictures are 16 lines low, and their last lines are hidden;
- music is in mono, stops when a picture is loaded, and plays 11 times.

The length of the CD pauses varies on a real drive; typical values are used.

## Files

- `controls.txt`: the keyboard controls
- `src/game`: the original sources, with small `FLOUPIX_NATIVE` changes
- `src/port`: replacement for SGL, and the SDL3 side
- `data`: background pictures
- `music`: CD tracks; a WAV file of the same name is used first if there is one
- `tools`, `tests`: sound and font extraction, comparison with the Saturn

## License

GNU GPL version 2 or later, see `GPL.TXT`. `src/port/vdp1.c` is based on
Mednafen. The font in `src/port/sgl_font.c` is Sega's and is not covered by it;
`make font` makes it again from SGL. Libraries have their own licenses.
