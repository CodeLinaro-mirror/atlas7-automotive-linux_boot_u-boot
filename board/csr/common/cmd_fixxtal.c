/*
 * Yanchang Li <yanchang@codeaurora.org>
 *
 * Copyright (c) 2015, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <common.h>
#include <command.h>
#include <asm/arch/cpu.h>
#include <asm/processor.h>
#include <asm/io.h>
#ifdef CONFIG_ARCH_ATLAS7
#define INTC_BASE               0x10220000
#define INTC_DEVID_OFS          0x48
#define INTC_DEV_ID_B1		0xb1
#define XTAL_DEF_VAL		"0x200900"
#define PWRC_WRITE_XTAL_REG	"pwrc 3064 "
#define PWRC_WRITE_XTAL_LDO_MUX "pwrc 3068 303f80"
#define LOAD_XTAL_CFG \
	"load ${bootinf} ${bootdev}" \
	":${bootpart} 42000000 /xtal_trim 0"

int do_fix_xtal(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	char str_val[10] = {0};
	char str_cmd[64] = {0};
	u32 hwver;
	int ret;
	int invalid = 0;

	ret = run_command(LOAD_XTAL_CFG, 0);
	if (ret < 0)
		return -1;
	strncpy(str_val, (char *)(0x42000000), 10);
	if (memcmp(str_val, "0x", 2)) {
		invalid = 1;
		strcpy(str_val, XTAL_DEF_VAL);
	}
	hwver = readl(INTC_BASE + INTC_DEVID_OFS) & 0xff;
	/* For B0 board, skip XTAL setting if no config file;
	 * For B1 board, should set XTAL with default value if
	 * no config file exists. */
	if (hwver != INTC_DEV_ID_B1 && invalid)
		return 0;
	strcat(str_cmd, PWRC_WRITE_XTAL_REG);
	strcat(str_cmd, str_val);
	run_command(str_cmd, 0);
	run_command(PWRC_WRITE_XTAL_LDO_MUX, 0);
	printf("Fix xtal: %s\n", str_cmd);
	return 0;
}

U_BOOT_CMD(
	fixxtal,	CONFIG_SYS_MAXARGS,	1,	do_fix_xtal,
	"fixxtal",
	""
);
#endif
