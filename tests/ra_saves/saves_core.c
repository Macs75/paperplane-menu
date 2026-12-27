/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu tests: a libretro core with a save chip whose size it finds by use, as mGBA's
 * (tests/smoke_retroarch_saves.py). $SAVES_SIZE "<at the load> <once played>": the save RAM's size it reports.
 * $SAVES_WRITE: how many bytes the game writes at the chip's start, each $SAVES_BYTE. $SAVES_CLOCK: the clock's size
 * (RETRO_MEMORY_RTC). "SAVES played" on stderr when the game has written. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RETRO_API_VERSION 1
#define RETRO_MEMORY_SAVE_RAM 0
#define RETRO_MEMORY_RTC 1
#define RETRO_ENVIRONMENT_SET_PIXEL_FORMAT 10
#define RETRO_PIXEL_FORMAT_RGB565 2

struct retro_game_geometry { unsigned base_width, base_height, max_width, max_height; float aspect_ratio; };
struct retro_system_timing { double fps, sample_rate; };
struct retro_system_av_info { struct retro_game_geometry geometry; struct retro_system_timing timing; };
struct retro_system_info { const char *library_name, *library_version, *valid_extensions; bool need_fullpath, block_extract; };
struct retro_game_info { const char *path; const void *data; size_t size; const char *meta; };
typedef bool (*retro_environment_t)(unsigned, void *);
typedef void (*retro_video_refresh_t)(const void *, unsigned, unsigned, size_t);
typedef void (*retro_audio_sample_t)(int16_t, int16_t);
typedef size_t (*retro_audio_sample_batch_t)(const int16_t *, size_t);
typedef void (*retro_input_poll_t)(void);
typedef int16_t (*retro_input_state_t)(unsigned, unsigned, unsigned, unsigned);

static retro_environment_t env_cb;
static retro_video_refresh_t video_cb;
static retro_audio_sample_batch_t audio_cb;
static retro_input_poll_t poll_cb;
static uint16_t frame[16 * 16];
static int16_t silence[2 * 800];
static uint8_t chip[0x20000], rtc[64], state[4];
static unsigned frames;

static size_t number(const char *name, int nth)
{
	const char *s = getenv(name);
	char *end;
	size_t n = s ? strtoul(s, &end, 0) : 0;
	return nth && s ? strtoul(end, NULL, 0) : n;
}

unsigned retro_api_version(void) { return RETRO_API_VERSION; }
void retro_set_environment(retro_environment_t cb) { env_cb = cb; }
void retro_set_video_refresh(retro_video_refresh_t cb) { video_cb = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb) { (void)cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audio_cb = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { poll_cb = cb; }
void retro_set_input_state(retro_input_state_t cb) { (void)cb; }
void retro_init(void)
{
	memset(chip, 0xff, sizeof chip);
	memset(rtc, 'c', sizeof rtc);
}
void retro_deinit(void) {}
void retro_get_system_info(struct retro_system_info *info)
{
	memset(info, 0, sizeof *info);
	info->library_name = "PP Saves";
	info->library_version = "1";
	info->valid_extensions = "sav";
}
void retro_get_system_av_info(struct retro_system_av_info *info)
{
	memset(info, 0, sizeof *info);
	info->geometry.base_width = info->geometry.max_width = 16;
	info->geometry.base_height = info->geometry.max_height = 16;
	info->geometry.aspect_ratio = 1.0f;
	info->timing.fps = 60.0;
	info->timing.sample_rate = 48000.0;
}
void retro_set_controller_port_device(unsigned port, unsigned device) { (void)port; (void)device; }
void retro_reset(void) {}
void retro_run(void)
{
	poll_cb();
	if (++frames == 3) {
		const char *byte = getenv("SAVES_BYTE");
		memset(chip, byte ? byte[0] : 'n', number("SAVES_WRITE", 0));
		fprintf(stderr, "SAVES played\n");
		fflush(stderr);
	}
	video_cb(frame, 16, 16, 32);
	audio_cb(silence, 800);
}
size_t retro_serialize_size(void) { return sizeof state; }
bool retro_serialize(void *data, size_t size) { if (size < sizeof state) return false; memcpy(data, state, sizeof state); return true; }
bool retro_unserialize(const void *data, size_t size) { if (size < sizeof state) return false; memcpy(state, data, sizeof state); return true; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char *code) { (void)index; (void)enabled; (void)code; }
bool retro_load_game(const struct retro_game_info *game)
{
	(void)game;
	unsigned fmt = RETRO_PIXEL_FORMAT_RGB565;
	env_cb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt);
	return true;
}
bool retro_load_game_special(unsigned type, const struct retro_game_info *info, size_t num) { (void)type; (void)info; (void)num; return false; }
void retro_unload_game(void) {}
unsigned retro_get_region(void) { return 0; }
void *retro_get_memory_data(unsigned id)
{
	return id == RETRO_MEMORY_SAVE_RAM ? chip : id == RETRO_MEMORY_RTC ? rtc : NULL;
}
size_t retro_get_memory_size(unsigned id)
{
	return id == RETRO_MEMORY_SAVE_RAM ? number("SAVES_SIZE", frames >= 3) : id == RETRO_MEMORY_RTC ? number("SAVES_CLOCK", 0) : 0;
}
