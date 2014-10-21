/* Copyright (C) 2014 Cambridge Silicon Radio Limited
 * Guo Zeng <guo.zeng@csr.com>
 *
 * SPDX-License-Identifier:     GPL-2.0+
 */


#include <common.h>
#include <command.h>
#include <asm/arch/cpu.h>
#include <asm/processor.h>
#include <asm/io.h>


#if defined(CONFIG_CMD_IOBG)
void sirfsoc_rtc_iobrg_wait_sync(void)
{
	while (readl(CPU_IO_BRIDGE + CPUIOBRG_CTRL))
		mdelay(1);
}

u32 sirfsoc_rtc_iobrg_readl(u32 addr)
{
	writel(addr, CPU_IO_BRIDGE + CPUIOBRG_ADDR);
	writel(0x00, CPU_IO_BRIDGE + CPUIOBRG_WRBE);
	writel(0x01, CPU_IO_BRIDGE + CPUIOBRG_CTRL);
	sirfsoc_rtc_iobrg_wait_sync();

	return readl(CPU_IO_BRIDGE + CPUIOBRG_DATA);
}

void sirfsoc_rtc_iobrg_writel(u32 val, u32 addr)
{
	writel(0xf1, CPU_IO_BRIDGE + CPUIOBRG_WRBE);
	writel(addr, CPU_IO_BRIDGE + CPUIOBRG_ADDR);
	writel(val, CPU_IO_BRIDGE + CPUIOBRG_DATA);
	writel(0x1, CPU_IO_BRIDGE + CPUIOBRG_CTRL);
	sirfsoc_rtc_iobrg_wait_sync();
}

int do_pwrc_indirect(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	u32 addr;
	u32 val;

	switch (argc) {
	case 2:
		addr = simple_strtoul(argv[1], NULL, 16);
		printf("0x%x\n", sirfsoc_rtc_iobrg_readl(addr));
		break;
	case 3:
		addr = simple_strtoul(argv[1], NULL, 16);
		val = simple_strtoul(argv[2], NULL, 16);
		sirfsoc_rtc_iobrg_writel(val, addr);
		break;
	default:
		return cmd_usage(cmdtp);
	}
	return 0;
}

U_BOOT_CMD(
	pwrc,	3,	1,	do_pwrc_indirect,
	"offset [val]",
	""
);

#endif
