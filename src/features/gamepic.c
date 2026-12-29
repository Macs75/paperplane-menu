/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu: "Game picture" (gamepic.h). */
#include <stdio.h>

#include "gamepic.h"
#include "listing.h"
#include "media_proto.h"

const char *const gp_words[GP_COUNT] = { "boxart", "box3d", "screenshot", "title", "logo", "mix-screenshot", "mix-title", "mix-screenshot-logo" };

/* A mix's background, box and logo: -1 for none. */
static const signed char g_mix[GP_COUNT - GP_KINDS][3] = {
	{ GP_SHOT, GP_BOX3D, GP_LOGO },
	{ GP_TITLE, GP_BOX3D, -1 },
	{ GP_SHOT, -1, GP_LOGO },
};

void gp_choose(int choice, const char *const path[GP_KINDS], char *out, size_t len)
{
	int n;
	if (choice < 0 || choice >= GP_COUNT) choice = GP_BOXART;
	if (choice < GP_KINDS) {
		n = snprintf(out, len, "%s", path[choice]);
	} else {
		const char *part[3];
		int have = 0;
		for (int i = 0; i < 3; i++) {
			const int k = g_mix[choice - GP_KINDS][i];
			part[i] = k < 0 ? "" : path[k][0] ? path[k] : MEDIA_MISSING;
			have |= k >= 0 && path[k][0];
		}
		n = have ? snprintf(out, len, "%c%s%c%s%c%s", MEDIA_MIX, part[0], MEDIA_MIX, part[1], MEDIA_MIX, part[2]) : -1;
	}
	if (n < 0 || (size_t)n >= len) out[0] = 0;
}

unsigned gp_dirs(int choice)
{
	static const unsigned dirs[GP_KINDS] = { MD_ART_DIRS, MD_BOX3D, MD_SHOTS, MD_TITLES, MD_LOGOS };
	unsigned d = 0;
	if (choice < 0 || choice >= GP_COUNT) choice = GP_BOXART;
	if (choice < GP_KINDS) return dirs[choice];
	for (int i = 0; i < 3; i++)
		if (g_mix[choice - GP_KINDS][i] >= 0) d |= dirs[g_mix[choice - GP_KINDS][i]];
	return d;
}
