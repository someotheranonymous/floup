/* Checks the SDL side without a window or devices: pad slots, effect channels
 * and music. Run by "make check". */
#define main floupix_program
#include "../src/port/platform_sdl.c"
#undef main

static int errors;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); errors++; } } while (0)

static SDL_Joystick *virtual_pad(void)
{
  SDL_VirtualJoystickDesc d;
  SDL_INIT_INTERFACE(&d);
  d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
  d.naxes = SDL_GAMEPAD_AXIS_COUNT;
  d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
  return SDL_OpenJoystick(SDL_AttachVirtualJoystick(&d));
}

static void read_now(uint16_t *pads)
{
  SDL_UpdateJoysticks();
  handle_events();
  read_pads(pads);
}

int main(void)
{
  static float out[RATE];
  static int16_t pcm[4000];
  uint16_t pads[PAD_SLOTS];
  SDL_Joystick *j[13];

  SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
  SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) return fail("SDL");

  /* 13 pads: slots go by order of first press, the press counts, 13th is out */
  for (int i = 0; i < 13; i++) {
    j[i] = virtual_pad();
    CHECK(j[i] != NULL);
    for (int a = SDL_GAMEPAD_AXIS_LEFT_TRIGGER; a <= SDL_GAMEPAD_AXIS_RIGHT_TRIGGER; a++)
      SDL_SetJoystickVirtualAxis(j[i], a, -32768);
  }
  read_now(pads);
  for (int i = 0; i < PAD_SLOTS; i++) CHECK(pads[i] == 0);
  SDL_SetJoystickVirtualButton(j[5], SDL_GAMEPAD_BUTTON_SOUTH, true);
  read_now(pads);
  CHECK(pads[0] == PER_DGT_TA);
  SDL_SetJoystickVirtualButton(j[5], SDL_GAMEPAD_BUTTON_SOUTH, false);
  for (int i = 0; i < 13; i++) {
    SDL_SetJoystickVirtualButton(j[i], SDL_GAMEPAD_BUTTON_START, true);
    read_now(pads);
  }
  for (int i = 0; i < PAD_SLOTS; i++) CHECK(pads[i] == PER_DGT_ST);

  /* unplugged: idle, others keep their place; back: same slot */
  SDL_SetJoystickVirtualButton(j[12], SDL_GAMEPAD_BUTTON_START, false);
  read_now(pads);
  SDL_DetachVirtualJoystick(SDL_GetJoystickID(j[5]));
  read_now(pads);
  CHECK(pads[0] == 0 && pads[1] == PER_DGT_ST);
  CHECK(!slot[0].connected);
  j[5] = virtual_pad();
  for (int a = SDL_GAMEPAD_AXIS_LEFT_TRIGGER; a <= SDL_GAMEPAD_AXIS_RIGHT_TRIGGER; a++)
    SDL_SetJoystickVirtualAxis(j[5], a, -32768);
  read_now(pads);
  CHECK(pads[0] == 0);
  SDL_SetJoystickVirtualButton(j[5], SDL_GAMEPAD_BUTTON_EAST, true);
  read_now(pads);
  CHECK(pads[0] == PER_DGT_TB);

  /* no key belongs to two players, and each layout has all 13 buttons */
  static int users[SDL_SCANCODE_COUNT];
  for (int l = 0; l < LAYOUTS; l++) {
    uint16_t all = 0;
    for (int i = 0; i < KEYS; i++)
      if (layouts[l][i].button) { all |= layouts[l][i].button; CHECK(++users[layouts[l][i].key] == 1); }
    CHECK(all == 0xfff8);
  }

  /* effects: 7 channels, last one of a field wins, taken for 0.733 s */
  SDL_AudioSpec spec = { SDL_AUDIO_S16, 1, RATE };
  audio = SDL_CreateAudioStream(&spec, &spec);
  for (int i = 0; i < 4000; i++) pcm[i] = 1000;
  plat_sound(0, pcm, 100);
  plat_sound(1, pcm, 4000);
  CHECK(channel[0].len == 4000 && !channel[1].pcm);
  for (int i = 0; i < 9; i++) { field_count++; plat_sound(1, pcm, 4000); }
  int used = 0;
  for (int i = 0; i < CHANNELS; i++) used += channel[i].pcm != NULL;
  CHECK(used == CHANNELS);
  int16_t got[4000];
  fill_audio(NULL, audio, 8000, 8000);
  CHECK(SDL_GetAudioStreamData(audio, got, 8000) == 8000);
  CHECK(got[0] == 4760 && got[3999] == 4760);
  field_count++;
  plat_sound(2, pcm, 100);
  for (int i = 0; i < CHANNELS; i++) CHECK(channel[i].len == 4000);
  fill_audio(NULL, audio, 2 * CHANNEL_FRAMES, 0);
  for (int i = 0; i < CHANNELS; i++) CHECK(channel[i].pcm == NULL);

  /* music: every track opens; the shortest one plays 11 times */
  for (int t = 10; t >= 2; t--) { plat_music(t); CHECK(music.on); }
  long frames = 0;
  while (music.on && frames < 60L * RATE * 60) {
    memset(out, 0, sizeof out);
    music_mix(out, 4096);
    frames += 4096;
  }
  CHECK(labs(frames - (11 * 1959539L + MUSIC_START + 10 * MUSIC_GAP)) <= 4096);
  plat_music(0);
  CHECK(!music.on);

  printf("%s platform: pads, effects, music\n", errors ? "FAIL" : "ok  ");
  return errors != 0;
}
