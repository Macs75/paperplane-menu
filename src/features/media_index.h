/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu: which game in a folder has which pictures and clips.
 *
 * Built by the worker after a folder is listed, from the media folders its listing saw: one directory read each, no
 * per-game stat. The places and their order are pp_media_places (listing.h); names are compared in any case, as FAT does.
 * A folder below a system's has the pictures beside its games first, then those of the system's folder that are for the
 * folders below too: EmulationStation keeps them all there. In the Ports folder (MD_PORT_DIRS), a script none of these
 * has a picture for gets its port's own (port_art.h). */
#ifndef PP_MEDIA_INDEX_H
#define PP_MEDIA_INDEX_H

#include "listing.h"

struct pp_media_index {
	/* Per item of the listing: 1 + its file's name's offset in pool, 0 for none. */
	uint32_t *art, *video, *label, *shot, *box3d, *title, *logo;
	char *pool;        /* the path of each folder that was read, then its files' names */
	uint32_t *folders; /* the paths' offsets in pool, in order */
	size_t n_folders;
	size_t count;      /* the listing's count */
	unsigned n_art, n_video, n_label, n_shot, n_box3d, n_title, n_logo;
};

/* dirs are the folders that were listed; l their listing. top: for a folder below a system's, the system's, with the
 * folders in it to read (enum pp_media_dir); else NULL. 0, or -1 with nothing kept (no memory). */
int pp_media_index_build(const char *const *dirs, int n, const char *top, unsigned top_dirs, const struct pp_listing *l,
                         struct pp_media_index *out);
void pp_media_index_free(struct pp_media_index *ix);
/* The full path of a file, a value of ix's art[], video[] and so on, into out (len bytes): "" for none, or when it does not
 * fit. */
void pp_media_index_path(const struct pp_media_index *ix, uint32_t file, char *out, size_t len);

#endif
