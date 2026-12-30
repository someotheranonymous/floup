/* Window, pads and sound, with SDL3. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define OV_EXCLUDE_STATIC_CALLBACKS
#include <vorbis/vorbisfile.h>

#include "SGL.H"
#include "platform.h"
#include "sgl_port.h"

#ifndef FLOUPIX_DATADIR
#define FLOUPIX_DATADIR "."
#endif

/* a 50 Hz Saturn draws 313 lines of 1820 cycles at 28.4375 MHz: 49.92 Hz */
#define FIELD_NS (1000000000ull * 1820 * 313 / 28437500)

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static unsigned field_count;
static bool show_input;

/* ---- data files ---- */

/* next to the program, one directory up (build/), or where it was installed */
static const char *find_file(const char *dir, const char *name)
{
  static char path[2048];
  const char *base = SDL_GetBasePath();
  const char *places[] = { "", "../", NULL };
  for (int i = 0; places[i]; i++) {
    snprintf(path, sizeof path, "%s%s%s/%s", base ? base : "", places[i], dir, name);
    if (SDL_GetPathInfo(path, NULL)) return path;
  }
  snprintf(path, sizeof path, "%s/%s/%s", FLOUPIX_DATADIR, dir, name);
  return path;
}

const char *plat_data_path(const char *name) { return find_file("data", name); }

/* ---- sound ---- */

#define RATE 44100

/* The sound driver has 7 channels. Each effect keeps one for as long as its
 * sequence lasts (704 ticks of 960 per second), even if the sample is shorter,
 * and is not played when all are taken. */
#define CHANNELS 7
#define CHANNEL_FRAMES (RATE * 704 / 960)
#define EFFECT_GAIN 0.680f
typedef struct { const int16_t *pcm; size_t len, pos; unsigned field; } CHANNEL;
static CHANNEL channel[CHANNELS];

/* CD audio: both sides are mixed to the centre. A track is played 1 + 10
 * times, with a short silence while the drive seeks. */
#define MUSIC_GAIN 0.844f
#define MUSIC_REPEATS 10
#define MUSIC_START (RATE * 410 / 1000)
#define MUSIC_GAP (RATE * 125 / 1000)
static struct { bool on; int repeats, silence; OggVorbis_File vf; FILE *wav; long wav_start; } music;
static SDL_AudioStream *audio;

/* reads stereo frames; 0 at the end of the track */
static int music_read(int16_t *buf, int frames)
{
  if (music.wav) return (int)fread(buf, 4, frames, music.wav);
  int section, n = ov_read(&music.vf, (char *)buf, frames * 4, SDL_BYTEORDER == SDL_BIG_ENDIAN, 2, 1, &section);
  return n > 0 ? n / 4 : 0;
}

static void music_mix(float *out, int frames)
{
  int16_t buf[2 * 512];
  while (music.on && frames > 0) {
    if (music.silence > 0) {
      int n = SDL_min(music.silence, frames);
      music.silence -= n; out += n; frames -= n;
      continue;
    }
    int n = music_read(buf, SDL_min(frames, 512));
    if (n == 0) {
      if (music.repeats-- <= 0) { music.on = false; break; }
      if (music.wav) fseek(music.wav, music.wav_start, SEEK_SET);
      else ov_pcm_seek(&music.vf, 0);
      music.silence = MUSIC_GAP;
      continue;
    }
    for (int i = 0; i < n; i++) out[i] += MUSIC_GAIN * ((float)buf[2 * i] + buf[2 * i + 1]);
    out += n; frames -= n;
  }
}

static void SDLCALL fill_audio(void *user, SDL_AudioStream *stream, int bytes, int total)
{
  (void)user; (void)total;
  while (bytes > 0) {
    float mix[512] = { 0 };
    int16_t pcm[512];
    int n = SDL_min((bytes + 1) / 2, 512);
    music_mix(mix, n);
    for (int c = 0; c < CHANNELS; c++) {
      CHANNEL *ch = &channel[c];
      if (!ch->pcm) continue;
      for (int i = 0; i < n && ch->pos < ch->len; i++) mix[i] += EFFECT_GAIN * ch->pcm[ch->pos++];
      if (ch->pos >= ch->len) { /* silent, but not free yet */
        ch->pos += n;
        if (ch->pos >= CHANNEL_FRAMES) ch->pcm = NULL;
      }
    }
    for (int i = 0; i < n; i++) pcm[i] = (int16_t)SDL_clamp(mix[i], -32768.0f, 32767.0f);
    SDL_PutAudioStreamData(stream, pcm, n * 2);
    bytes -= n * 2;
  }
}

void plat_sound(int num, const int16_t *pcm, size_t frames)
{
  (void)num;
  if (!audio) return;
  SDL_LockAudioStream(audio);
  for (int c = 0; c < CHANNELS; c++) {
    /* a channel only counts as taken from the next field on, so the last
     * effect started in a field replaces the others */
    if (channel[c].pcm && channel[c].field != field_count) continue;
    channel[c] = (CHANNEL){ pcm, frames, 0, field_count };
    break;
  }
  SDL_UnlockAudioStream(audio);
}

/* a plain 16-bit stereo WAV file is used when present, for exact CD sound */
static FILE *open_wav(const char *path, long *start)
{
  unsigned char h[12], c[8], f[16];
  FILE *fp = fopen(path, "rb");
  bool ok = false;
  if (!fp) return NULL;
  if (fread(h, 1, 12, fp) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) goto bad;
  while (fread(c, 1, 8, fp) == 8) {
    long size = (long)(c[4] | c[5] << 8 | c[6] << 16 | (unsigned long)c[7] << 24);
    if (!memcmp(c, "data", 4)) {
      *start = ftell(fp);
      if (ok) return fp;
      break;
    }
    if (!memcmp(c, "fmt ", 4) && size >= 16) {
      if (fread(f, 1, 16, fp) != 16) break;
      ok = f[0] == 1 && f[2] == 2 && f[14] == 16 && (f[4] | f[5] << 8 | f[6] << 16) == RATE;
      size -= 16;
    }
    if (fseek(fp, size + (size & 1), SEEK_CUR)) break;
  }
bad:
  fprintf(stderr, "floupix: %s is not a 16-bit stereo 44100 Hz WAV file\n", path);
  fclose(fp);
  return NULL;
}

void plat_music(int track)
{
  static const char *const names[] = { "3", "ur", "bzzz", "mervent", "japotoyfx",
                                       "bbchien", "fenjap", "inter", "winsys" };
  static bool open;
  char name[64];
  if (!audio) return;
  SDL_LockAudioStream(audio);
  if (open) {
    if (music.wav) fclose(music.wav); else ov_clear(&music.vf);
  }
  memset(&music, 0, sizeof music);
  open = false;
  if (track >= 2 && track < 2 + (int)SDL_arraysize(names)) {
    snprintf(name, sizeof name, "%s.wav", names[track - 2]);
    music.wav = SDL_GetPathInfo(find_file("music", name), NULL)
              ? open_wav(find_file("music", name), &music.wav_start) : NULL;
    snprintf(name, sizeof name, "%s.ogg", names[track - 2]);
    open = music.wav || ov_fopen(find_file("music", name), &music.vf) == 0;
    if (open && !music.wav) {
      vorbis_info *vi = ov_info(&music.vf, -1);
      if (vi->channels != 2 || vi->rate != RATE) { ov_clear(&music.vf); open = false; }
    }
    if (!open) fprintf(stderr, "floupix: cannot play %s\n", find_file("music", name));
    music.on = open;
    music.repeats = MUSIC_REPEATS;
    music.silence = sys_fast_load ? 0 : MUSIC_START;
  }
  SDL_UnlockAudioStream(audio);
}

/* ---- pads ---- */

/* Pads and sets of keys are "sources". A source gets the first free slot
 * the first time one of its buttons is pressed, and keeps it. */
typedef struct {
  bool used, connected;
  int layout;            /* set of keys, or -1 */
  SDL_JoystickID id;
  SDL_GUID guid;
  uint16_t buttons;
} SLOT;
static SLOT slot[PAD_SLOTS];

/* which button each key gives, and to which set of keys it belongs */
static struct { uint8_t layout; uint16_t button; } key_map[SDL_SCANCODE_COUNT];
static int layouts;

/* Reads the keyboard controls; see controls.txt for the format. Wrong lines
 * are reported and skipped. Returns the number of them, or -1 without file. */
static int read_controls(const char *path)
{
  static const struct { const char *name; uint16_t button; } buttons[] = {
    { "left", PER_DGT_KL }, { "right", PER_DGT_KR }, { "up", PER_DGT_KU }, { "down", PER_DGT_KD },
    { "A", PER_DGT_TA }, { "B", PER_DGT_TB }, { "C", PER_DGT_TC }, { "X", PER_DGT_TX },
    { "Y", PER_DGT_TY }, { "Z", PER_DGT_TZ }, { "L", PER_DGT_TL }, { "R", PER_DGT_TR },
    { "start", PER_DGT_ST } };
  static const char blank[] = " \t\r\n";
  char line[256];
  int errors = 0;
  FILE *f = fopen(path, "r");

  memset(key_map, 0, sizeof key_map);
  layouts = 0;
  if (!f) {
    fprintf(stderr, "floupix: cannot read %s, the keyboard will not work\n", path);
    return -1;
  }
  for (int n = 1; fgets(line, sizeof line, f); n++) {
    char *word = line + strspn(line, blank), *end = word + strlen(word);
    const char *error = NULL;
    uint16_t button = 0;
    while (end > word && strchr(blank, end[-1])) *--end = 0;
    if (!*word || *word == '#') continue;
    char *key = word + strcspn(word, blank);
    if (*key) *key++ = 0;
    key += strspn(key, blank);

    if (!SDL_strcasecmp(word, "keys")) {
      if (layouts < PAD_SLOTS) { layouts++; continue; }
      error = "too many players";
    }
    for (size_t i = 0; i < SDL_arraysize(buttons); i++)
      if (!SDL_strcasecmp(word, buttons[i].name)) button = buttons[i].button;
    SDL_Scancode code = SDL_GetScancodeFromName(key);
    if (error) { }
    else if (!button) error = "unknown button";
    else if (!layouts) error = "\"keys\" must come first";
    else if (code == SDL_SCANCODE_UNKNOWN) error = "unknown key";
    else if (code == SDL_SCANCODE_ESCAPE || code == SDL_SCANCODE_F11) error = "reserved key";
    else if (key_map[code].button) error = "key already used";
    if (error) {
      fprintf(stderr, "floupix: %s, line %d: %s: %s %s\n", path, n, error, word, key);
      errors++;
      continue;
    }
    key_map[code].layout = (uint8_t)(layouts - 1);
    key_map[code].button = button;
  }
  fclose(f);
  return errors;
}

/* A B C from left to right with Z above, as on the Saturn pad: these are the
 * buttons used during a match. X and Y are only for the menus. */
static const struct { SDL_GamepadButton from; uint16_t to; } pad_map[] = {
  { SDL_GAMEPAD_BUTTON_DPAD_LEFT, PER_DGT_KL }, { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, PER_DGT_KR },
  { SDL_GAMEPAD_BUTTON_DPAD_UP, PER_DGT_KU }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN, PER_DGT_KD },
  { SDL_GAMEPAD_BUTTON_WEST, PER_DGT_TA }, { SDL_GAMEPAD_BUTTON_SOUTH, PER_DGT_TB },
  { SDL_GAMEPAD_BUTTON_EAST, PER_DGT_TC }, { SDL_GAMEPAD_BUTTON_NORTH, PER_DGT_TZ },
  { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, PER_DGT_TX }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, PER_DGT_TY },
  { SDL_GAMEPAD_BUTTON_START, PER_DGT_ST },
};

static uint16_t read_layout(int l)
{
  const bool *keys = SDL_GetKeyboardState(NULL);
  uint16_t b = 0;
  for (int i = 0; i < SDL_SCANCODE_COUNT; i++)
    if (keys[i] && key_map[i].layout == l) b |= key_map[i].button;
  return b;
}

static uint16_t read_gamepad(SDL_Gamepad *g)
{
  const int half = 16384;
  uint16_t b = 0;
  for (size_t i = 0; i < SDL_arraysize(pad_map); i++)
    if (SDL_GetGamepadButton(g, pad_map[i].from)) b |= pad_map[i].to;
  int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
  if (x < -half) b |= PER_DGT_KL;
  if (x > half) b |= PER_DGT_KR;
  if (y < -half) b |= PER_DGT_KU;
  if (y > half) b |= PER_DGT_KD;
  if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > half) b |= PER_DGT_TL;
  if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > half) b |= PER_DGT_TR;
  return b;
}

/* which slot a source plays in, giving it one if it needs it */
static SLOT *slot_of(int layout, SDL_JoystickID id, uint16_t buttons)
{
  SLOT *s = NULL;
  SDL_GUID guid = { 0 };
  for (int i = 0; i < PAD_SLOTS; i++)
    if (slot[i].used && slot[i].connected && slot[i].layout == layout && slot[i].id == id) return &slot[i];
  if (!buttons) return NULL;

  if (layout < 0) guid = SDL_GetJoystickGUIDForID(id);
  /* a pad that comes back gets its slot back */
  for (int i = 0; i < PAD_SLOTS && !s; i++)
    if (slot[i].used && !slot[i].connected && layout < 0 && !memcmp(&slot[i].guid, &guid, sizeof guid)) s = &slot[i];
  for (int i = 0; i < PAD_SLOTS && !s; i++) if (!slot[i].used) s = &slot[i];
  for (int i = 0; i < PAD_SLOTS && !s; i++) if (!slot[i].connected) s = &slot[i];
  if (!s) return NULL;
  *s = (SLOT){ .used = true, .connected = true, .layout = layout, .id = id, .guid = guid };
  return s;
}

static void read_pads(uint16_t pads[PAD_SLOTS])
{
  int n = 0;
  SDL_JoystickID *ids = SDL_GetGamepads(&n);
  for (int i = 0; i < PAD_SLOTS; i++) slot[i].buttons = 0;
  for (int l = 0; l < layouts; l++) {
    uint16_t b = read_layout(l);
    SLOT *s = slot_of(l, 0, b);
    if (s) s->buttons = b;
  }
  for (int i = 0; i < n; i++) {
    SDL_Gamepad *g = SDL_GetGamepadFromID(ids[i]);
    if (!g && !(g = SDL_OpenGamepad(ids[i]))) continue;
    uint16_t b = read_gamepad(g);
    SLOT *s = slot_of(-1, ids[i], b);
    if (s) s->buttons = b;
  }
  SDL_free(ids);
  for (int i = 0; i < PAD_SLOTS; i++) {
    static uint16_t before[PAD_SLOTS];
    pads[i] = slot[i].buttons;
    if (show_input && pads[i] != before[i]) {
      static const char names[] = "LZYXRBCAS^v<>"; /* from bit 3 up, S is Start */
      printf("player %d:", i + 1);
      for (int b = 0; b < 13; b++) if (pads[i] & (8 << b)) printf(" %c", names[b]);
      printf("\n");
      fflush(stdout);
    }
    before[i] = pads[i];
  }
}

/* ---- screen ---- */

static void quit(void)
{
  if (audio) SDL_DestroyAudioStream(audio);
  SDL_Quit();
  exit(0);
}

/* Whole pictures only, no tearing. The game keeps its own 49.92 Hz pace; a
 * display slower than that would hold it back, so vsync stays off there. */
static void set_vsync(void)
{
  const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
  bool slow = m && m->refresh_rate > 0 && m->refresh_rate < 49.9f;
  if (!SDL_SetRenderVSync(renderer, slow ? 0 : 1))
    fprintf(stderr, "floupix: no vertical sync: %s\n", SDL_GetError());
}

static void handle_events(void)
{
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_EVENT_QUIT) quit();
    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
      if (show_input) printf("key %s\n", SDL_GetScancodeName(e.key.scancode));
      if (e.key.scancode == SDL_SCANCODE_ESCAPE) quit();
      if (e.key.scancode == SDL_SCANCODE_F11)
        SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
    }
    if (e.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED) set_vsync();
    if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
      for (int i = 0; i < PAD_SLOTS; i++)
        if (slot[i].layout < 0 && slot[i].id == e.gdevice.which) slot[i].connected = false;
      SDL_CloseGamepad(SDL_GetGamepadFromID(e.gdevice.which));
    }
  }
}

void plat_field(uint16_t screen[SCREEN_H][SCREEN_W], uint16_t pads[PAD_SLOTS])
{
  static Uint64 next;
  static Uint32 rgb[SCREEN_H][SCREEN_W];

  for (int y = 0; y < SCREEN_H; y++)
    for (int x = 0; x < SCREEN_W; x++) {
      uint32_t c = screen[y][x];
      rgb[y][x] = (c & 0x1f) << 19 | (c & 0x3e0) << 6 | (c & 0x7c00) >> 7;
    }
  SDL_UpdateTexture(texture, NULL, rgb, sizeof rgb[0]);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_RenderTexture(renderer, texture, NULL, NULL);
  SDL_RenderPresent(renderer);

  Uint64 now = SDL_GetTicksNS();
  next += FIELD_NS;
  if (now > next + 5 * FIELD_NS || !field_count) next = now + FIELD_NS; /* too late to catch up */
  else if (now < next) SDL_DelayPrecise(next - now);
  field_count++;

  handle_events();
  read_pads(pads);
}

static int fail(const char *what)
{
  fprintf(stderr, "floupix: %s: %s\n", what, SDL_GetError());
  return 1;
}

int main(int argc, char **argv)
{
  const char *controls = NULL;
  int scale = 3;
  SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;

  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--fullscreen")) flags |= SDL_WINDOW_FULLSCREEN;
    else if (!strcmp(argv[i], "--fast-load")) sys_fast_load = 1;
    else if (!strcmp(argv[i], "--show-input")) show_input = true;
    else if (!strcmp(argv[i], "--controls") && i + 1 < argc) controls = argv[++i];
    else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = SDL_clamp(atoi(argv[++i]), 1, 20);
    else {
      printf("usage: floupix [--fullscreen] [--scale N] [--fast-load] [--show-input]\n"
             "               [--controls FILE]\n"
             "  --fast-load  skip the pauses of the Saturn's CD drive\n"
             "  --show-input print the keys and buttons received\n"
             "  --controls   read the keyboard controls from FILE, not controls.txt\n"
             "F11 switches to full screen, Escape quits. See README for the controls.\n");
      return strcmp(argv[i], "--help") != 0;
    }
  }

  SDL_SetAppMetadata("Floupix Ping-Pong", NULL, NULL);
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return fail("cannot start SDL");
  if (!SDL_CreateWindowAndRenderer("Floupix Ping-Pong", SCREEN_W * scale, SCREEN_H * scale, flags, &window, &renderer))
    return fail("cannot open a window");
  read_controls(controls ? controls : find_file(".", "controls.txt"));
  set_vsync();
  SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, SCREEN_H, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
  texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_W, SCREEN_H);
  if (!texture) return fail("cannot create the screen");
  SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
  SDL_HideCursor();

  if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 1, RATE };
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, fill_audio, NULL);
  }
  if (audio) SDL_ResumeAudioStreamDevice(audio);
  else fail("no sound");

  ss_main();
  return 0;
}
