/* Copyright (C) 2014 Cambridge Silicon Radio Limited
 * hao liu <hao.liu@csr.com>
 *
 * SPDX-License-Identifier:     GPL-2.0+
 */


#include <common.h>
#include <command.h>
#include <asm/utils.h>
#include <asm/io.h>

#if defined(CONFIG_CMD_VALIDATION)
void cpu_wfe(void)
{
	__asm__ ("wfe\n" : : : );
}

int do_cpuwfe(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	switch (argc) {
	case 1:
		cpu_wfe();
		break;
	default:
		return cmd_usage(cmdtp);
	}
	return 0;
}

U_BOOT_CMD(
	cpuwfe, 2, 0, do_cpuwfe,
	"bt_cpuclk_bypass\n",
	"bt_cpuclk_bypass: using 26Mhz, cpu is waiting\n"
);
#endif
