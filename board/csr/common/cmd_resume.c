/* Copyright (C) 2014 Cambridge Silicon Radio Limited
 * Yanchang Li <yanchang.li@csr.com>
 *
 * SPDX-License-Identifier:	 GPL-2.0+
 */
#include <common.h>
#include <command.h>
#include <asm/arch/pwrc.h>
#include <asm/processor.h>
#include <asm/io.h>

int do_a7da_resume(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	u32 addr;

	cleanup_before_linux();
	addr = readl(ATLAS7_PWRC_SCRATCH_PAD7);
	((void (*)(void))addr)();
	return 0;
}

bool is_resume_required(void)
{
	return  !!readl(ATLAS7_PWRC_SCRATCH_PAD10);
}

U_BOOT_CMD(
	resume,	CONFIG_SYS_MAXARGS,	1,	do_a7da_resume,
	"resume",
	""
);
