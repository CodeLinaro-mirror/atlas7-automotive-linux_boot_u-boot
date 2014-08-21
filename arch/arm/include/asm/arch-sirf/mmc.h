/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation's version 2 of
 * the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#ifndef __SIRF_MMC_H
#define __SIRF_MMC_H

#ifdef CONFIG_ARCH_MARCO
#define SD_MODULE_BASE			0xCD000000
#else
#define SD_MODULE_BASE			0x56000000
#endif

#ifdef CONFIG_ARCH_ATLAS7
#define SD_REG_BASE(index) ((index < 2) ? \
		(0x16000000 + (index) * 0x00100000) : \
		(0x14000000 + (index) * 0x00100000))
#else
#define SD_REG_BASE(index)		(SD_MODULE_BASE + (index) * 0x00100000)
#endif

int sirf_sdhci_init(u32 regbase, u32 max_clk, u32 min_clk, u32 quirks);

#endif /* __SIRF_MMC_H */
