/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu: the systems with more than one emulator (emulators.h). scripts/systems_list.py reads the rows. */
#include <stddef.h>
#include <string.h>

#include "emulators.h"

static const char *const ex_mgba[] = { "gba", NULL };
static const char *const ex_arqgba[] = { "gba", "bin", NULL };
static const char *const ex_supafaust[] = { "sfc", "smc", "swc", "fig", NULL };
static const char *const ex_arqsnes[] = { "sfc", "smc", "bs", "st", NULL };

static const struct pp_emulator g_rows[] = {
	{ "GBA",  "mgba",       "mGBA",               "mgba_libretro.so",               ex_mgba,      0 },
	{ "GBA",  "gpsp",       "gpSP",               "gpsp_libretro.so",               NULL,         0 },
	{ "GBA",  "arqgba",     "arqGBA",             "arq_gba_libretro.so",            ex_arqgba,    PP_EMU_F_CASUAL },
	{ "SNES", "snes9x",     "Snes9x",             "snes9x_libretro.so",             NULL,         0 },
	{ "SNES", "supafaust",  "Supafaust",          "mednafen_supafaust_libretro.so", ex_supafaust, PP_EMU_F_CASUAL },
	{ "SNES", "arqsnes",    "arqSNES",            "arq_snes_libretro.so",           ex_arqsnes,   PP_EMU_F_CASUAL },
	{ "PSP",  "standalone", "PPSSPP",             NULL,                             NULL,         0 },
	{ "PSP",  "retroarch",  "PPSSPP (RetroArch)", "ppsspp_libretro.so",             NULL,         0 },
};
#define ROWS ((int)(sizeof g_rows / sizeof g_rows[0]))

static unsigned g_absent; /* a bit a row: pp_emu_look */

const char *pp_emu_system(int k)
{
	for (int i = 0; i < ROWS; i++)
		if ((!i || strcmp(g_rows[i].system, g_rows[i - 1].system)) && k-- == 0) return g_rows[i].system;
	return "";
}

static const struct pp_emulator *row(const char *system, int i, unsigned absent)
{
	for (int k = 0; k < ROWS; k++)
		if (!(absent >> k & 1u) && !strcmp(g_rows[k].system, system) && i-- == 0) return &g_rows[k];
	return NULL;
}

const struct pp_emulator *pp_emu_row(const char *system, int i) { return row(system, i, 0); }

const struct pp_emulator *pp_emu_find(const char *system, const char *word)
{
	const struct pp_emulator *e = NULL;
	for (int i = 0; (e = pp_emu_row(system, i)) && strcmp(e->word, word); i++) {}
	return e;
}

const struct pp_emulator *pp_emu_of_core(const char *system, const char *core)
{
	const struct pp_emulator *e = NULL;
	for (int i = 0; core && (e = pp_emu_row(system, i)) && (!e->core || strcmp(e->core, core)); i++) {}
	return e;
}

int pp_emu_standalone(const struct pp_emulator *e) { return e && !e->core; }

void pp_emu_look(int (*there)(const struct pp_emulator *e))
{
	g_absent = 0;
	for (int k = 0; k < ROWS; k++)
		if (!there(&g_rows[k])) g_absent |= 1u << k;
}

const struct pp_emulator *pp_emu_offer(const char *system, int i) { return row(system, i, g_absent); }

int pp_emu_offers(const char *system)
{
	int n = 0;
	while (pp_emu_offer(system, n)) n++;
	return n;
}

static const struct {
	const char *core, *name;
	const char *loose; /* the systems whose loose states are its (pp_loose_core), a blank round each */
} g_cores[] = {
	{ "gpsp_libretro.so",               "gpSP",              " GBA " },
	{ "gambatte_libretro.so",           "Gambatte",          " GBC GB " },
	{ "mgba_libretro.so",               "mGBA",              " SGB " },
	{ "fceumm_libretro.so",             "FCEUmm",            " NES " },
	{ "snes9x_libretro.so",             "Snes9x",            " SNES " },
	{ "parallel_n64_libretro.so",       "ParaLLEl N64",      " N64 " },
	{ "picodrive_libretro.so",          "PicoDrive",         " MD SMS GG SG1000 SEGACD 32X " },
	{ "flycastvl_libretro.so",          "Flycast",           " DC " },
	{ "pcsx_rearmed_libretro.so",       "PCSX-ReARMed",      " PS " },
	{ "ppsspp_libretro.so",             "PPSSPP",            " PSP " },
	{ "mednafen_pce_fast_libretro.so",  "Beetle PCE Fast",   " PCE " },
	{ "fbneo_libretro.so",              "FinalBurn Neo",     " ARCADE NEOGEO " },
	{ "race_libretro.so",               "RACE",              " NGP NGPC " },
	{ "mednafen_wswan_libretro.so",     "Beetle WonderSwan", " WSC WS " },
	{ "potator_libretro.so",            "Potator",           " SUPA " },
	{ "stella_libretro.so",             "Stella",            " A2600 " },
	{ "handy_libretro.so",              "Handy",             " LYNX " },
	{ "pokemini_libretro.so",           "PokeMini",          " PKM " },
	{ "fake08_libretro.so",             "fake-08",           " PICO8 " },
	{ "arq_gba_libretro.so",            "arqGBA",            "" },
	{ "mednafen_supafaust_libretro.so", "Beetle Supafaust",  "" },
	{ "arq_snes_libretro.so",           "arqSNES",           "" },
};
#define CORES (sizeof g_cores / sizeof g_cores[0])

const char *pp_core_name(const char *core)
{
	for (size_t i = 0; core && i < CORES; i++)
		if (!strcmp(g_cores[i].core, core)) return g_cores[i].name;
	return "";
}

const char *pp_loose_core(const char *system)
{
	const size_t n = strlen(system);
	for (size_t i = 0; n && i < CORES; i++)
		for (const char *p = g_cores[i].loose; (p = strstr(p, system)); p += n)
			if (p[-1] == ' ' && p[n] == ' ') return g_cores[i].core;
	return NULL;
}
