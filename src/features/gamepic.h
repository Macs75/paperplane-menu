/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu: "Game picture", which of a game's pictures the list's preview shows (settings.h game_picture).
 *
 * One picture: the chosen one and no other, "" for a game without it. A mix, put together by the media helper
 * (media_proto.h MEDIA_MIX): the screenshot with the 3D box at its lower left and the logo above, the title screen with
 * the box alone, as the name is on it, or the screenshot with the logo alone. A piece the game does not have leaves its
 * place empty: nothing stands in for it, so that what is missing can be seen. Pure. */
#ifndef PP_GAMEPIC_H
#define PP_GAMEPIC_H

#include <stddef.h>

/* In the order Settings shows. */
enum pp_game_picture { GP_BOXART, GP_BOX3D, GP_SHOT, GP_TITLE, GP_LOGO, GP_MIX_SHOT, GP_MIX_TITLE, GP_MIX_SHOT_LOGO, GP_COUNT };
#define GP_KINDS 5 /* the single pictures: the first five */

/* The words of settings.txt (game_picture=). */
extern const char *const gp_words[GP_COUNT];

/* What to show for a game with the pictures of path[GP_KINDS] ("" for none) into out: a path, a mix for the helper
 * (MEDIA_MIX before each of three: background, box, logo; "" for one that is not in the mix, MEDIA_MISSING for one the
 * game does not have), or "" for none (also when it does not fit). */
void gp_choose(int choice, const char *const path[GP_KINDS], char *out, size_t len);
/* The folders a choice takes its pictures from (listing.h enum pp_media_dir): the preview has an art area with one. */
unsigned gp_dirs(int choice);

#endif
