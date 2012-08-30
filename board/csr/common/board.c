/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 * Wang Rong<Rong.Wang@csr.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <common.h>
#include <asm/io.h>
#include <asm/arch/mmc.h>
#include <asm/arch/efuse.h>
#include <asm/arch/rst.h>

DECLARE_GLOBAL_DATA_PTR;

int dram_init (void)
{
	gd->bd->bi_dram[0].start = CONFIG_SYS_SDRAM_BASE;
	gd->bd->bi_dram[0].size = CONFIG_SYS_SDRAM_SIZE;

	gd->ram_size = CONFIG_SYS_SDRAM_SIZE;

	return 0;
}

int board_init (void)
{
#ifdef	CONFIG_MACH_TYPE
	gd->bd->bi_arch_number = CONFIG_MACH_TYPE;
#endif
	gd->bd->bi_boot_params = CONFIG_SYS_BOOT_PARAM_ADDR;

	return 0;
}

void reset_cpu(unsigned long ignored)
{
	writel(SYS_RST, RESET_SR0_SET);
	while(1);
}

int board_mmc_init(struct mmc *mmc)
{
	sirf_sdhci_init(SD_REG_BASE(CONFIG_SIRF_MMC_IDX), 25000000, 400000, 2);
	return 0;
}

void get_board_serial(struct tag_serialnr *serialnr)
{
	serialnr->low = readl(EFUSE0_OUT0);
	serialnr->high= readl(EFUSE0_OUT1);
}
