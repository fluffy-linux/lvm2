/*
 * Copyright (C) 2001-2004 Sistina Software, Inc. All rights reserved.
 * Copyright (C) 2004-2007 Red Hat, Inc. All rights reserved.
 *
 * This file is part of LVM2.
 *
 * This copyrighted material is made available to anyone wishing to use,
 * modify, copy, or redistribute it subject to the terms and conditions
 * of the GNU General Public License v.2.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include "tools.h"

#include "lvm2cmdline.h"

int main(int argc, char **argv)
{
	/* coverity[os_cmd_sink] intentionally passing argv */
	return lvm2_main(argc, argv);
}

#if defined(READLINE_SUPPORT) || defined(EDITLINE_SUPPORT)

#include <dlfcn.h>

#define SHELL_LIB "liblvm-shell.so"

/*
 * List the library in an ELF note, so that what packages lvm can tell
 * without running it; see
 * https://uapi-group.org/specifications/specs/elf_dlopen_metadata/.
 */
#define DLOPEN_NOTE \
	"[{\"feature\":\"shell\",\"description\":\"lvm's own command line\"," \
	"\"priority\":\"recommended\",\"soname\":[\"" SHELL_LIB "\"]}]"
static const struct {
	uint32_t namesz, descsz, type;
	char name[4];
	char desc[(sizeof(DLOPEN_NOTE) + 3) / 4 * 4];
} _dlopen_note
	__attribute__((used, section(".note.dlopen"), aligned(4)))
	= { 4, sizeof(DLOPEN_NOTE), 0x407c0c0a, "FDO", DLOPEN_NOTE };

/* The shell, lvm-shell.c, is opened here so that lvm does without readline. */
int lvm_shell(struct cmd_context *cmd, struct cmdline_context *cmdline)
{
	void *lib = dlopen(SHELL_LIB, RTLD_NOW);
	int (*shell)(struct cmd_context *, struct cmdline_context *) =
		lib ? dlsym(lib, "lvm_shell") : NULL;

	if (!shell) {
		log_error("The LVM shell is not available: %s", dlerror());
		log_error("Please supply an LVM command.");
		return EINVALID_CMD_LINE;
	}

	return shell(cmd, cmdline);
}

#endif	/* READLINE_SUPPORT || EDITLINE_SUPPORT */
