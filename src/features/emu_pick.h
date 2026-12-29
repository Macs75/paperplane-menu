/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu: the emulator a game starts in from its start: the one chosen in Settings, else the system's
 * default. Where the image does not have it, or its core does not take the game's type of file, the next one that does. */
#ifndef PP_EMU_PICK_H
#define PP_EMU_PICK_H

#include "emulators.h"

/* 1 when e's core takes rom by its name; a zip by the names in it, read only for a core that leaves out a type. */
int pp_emu_takes(const struct pp_emulator *e, const char *rom);
/* word: as chosen, "" for none. there: 1 for an emulator the image has. NULL for a system with one emulator. */
const struct pp_emulator *pp_emu_pick(const struct pp_system *sys, const char *word, const char *rom,
                                      int (*there)(const struct pp_system *sys, const struct pp_emulator *e));

#endif
