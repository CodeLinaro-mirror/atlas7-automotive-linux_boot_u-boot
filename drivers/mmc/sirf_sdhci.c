/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 * Wang Rong<Rong.Wang@csr.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include <common.h>
#include <malloc.h>
#include <sdhci.h>
#include <asm/arch/mmc.h>

#define CONTROLLER_NAME "SiRF SDHCI"
#define SIRF_CLK_DELAY_SETTING_OFFSET 0x4c

int sirf_sdhci_init(u32 regbase, u32 max_clk, u32 min_clk, u32 quirks)
{
	struct sdhci_host *host = NULL;
	host = (struct sdhci_host *)malloc(sizeof(struct sdhci_host));
	if (!host) {
		printf("sdhci_host malloc fail!\n");
		return 1;
	}

	host->name = CONTROLLER_NAME;
	host->ioaddr = (void *)regbase;
	host->quirks = quirks;

#ifndef CONFIG_ARCH_ATLAS7
	sdhci_writel(host, 0x60, SIRF_CLK_DELAY_SETTING_OFFSET);
#endif

	host->voltages = MMC_VDD_32_33 | MMC_VDD_33_34 | MMC_VDD_165_195;

	if (quirks & SDHCI_QUIRK_REG32_RW)
		host->version = sdhci_readl(host, SDHCI_HOST_VERSION - 2) >> 16;
	else
		host->version = sdhci_readw(host, SDHCI_HOST_VERSION);

	host->host_caps = MMC_MODE_HC | MMC_MODE_8BIT | MMC_MODE_HS_52MHz;

	add_sdhci(host, max_clk, min_clk);

	if (quirks & SDHCI_QUIRK_NO_HISPD_BIT)
		host->cfg.host_caps &= ~MMC_MODE_HS_52MHz;

	return 0;
}
