/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PaperPlane menu: the emulator a game starts in (emu_pick.h). */
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "emu_pick.h"
#include "ss_ident.h"

struct types {
	const char *const *exts;
	int files, takes;
};

static void one(void *ctx, const char *name, size_t len, uint64_t size, uint32_t crc)
{
	struct types *t = ctx;
	(void)size;
	(void)crc;
	t->files++;
	for (int i = 0; t->exts[i]; i++) {
		const size_t n = strlen(t->exts[i]);
		if (len > n && name[len - n - 1] == '.' && !strncasecmp(name + len - n, t->exts[i], n)) t->takes = 1;
	}
}

/* A zip that can't be read is the core's to refuse. */
static int zip_takes(const char *path, struct types *t)
{
	/* A game's zip has a few names: its last bytes first, then as many as the longest comment allows. */
	static const size_t tail[] = { 4096, 65557 + 4096 };
	struct stat st;
	const int fd = open(path, O_RDONLY | O_CLOEXEC);
	int r = -1;
	if (fd >= 0 && fstat(fd, &st) == 0) {
		for (size_t k = 0; r < 0 && k < sizeof tail / sizeof tail[0]; k++) {
			const size_t n = (long long)st.st_size < (long long)tail[k] ? (size_t)st.st_size : tail[k];
			unsigned char *b = malloc(n + 1);
			t->files = t->takes = 0;
			if (b && pread(fd, b, n, st.st_size - (off_t)n) == (ssize_t)n) r = ss_zip_each(b, n, (uint64_t)st.st_size, one, t);
			free(b);
		}
	}
	if (fd >= 0) close(fd);
	return r != 0 || !t->files || t->takes;
}

int pp_emu_takes(const struct pp_emulator *e, const char *rom)
{
	struct types t = { e->exts, 0, 0 };
	const char *file = strrchr(rom, '/');
	file = file ? file + 1 : rom;
	const size_t n = strlen(file);
	if (!e->exts) return 1;
	if (n > 4 && !strcasecmp(file + n - 4, ".zip")) return zip_takes(rom, &t);
	one(&t, file, n, 0, 0);
	return t.takes;
}

const struct pp_emulator *pp_emu_pick(const struct pp_system *sys, const char *word, const char *rom,
                                      int (*there)(const struct pp_system *sys, const struct pp_emulator *e))
{
	const struct pp_emulator *const chosen = *word ? pp_emu_find(sys->key, word) : NULL, *e;
	if (chosen && there(sys, chosen) && pp_emu_takes(chosen, rom)) return chosen;
	for (int i = 0; (e = pp_emu_row(sys->key, i)); i++)
		if (e != chosen && there(sys, e) && pp_emu_takes(e, rom)) return e;
	return pp_emu_of_core(sys->key, sys->core); /* none of them: named in the message */
}
