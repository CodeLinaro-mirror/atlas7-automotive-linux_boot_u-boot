/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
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

#ifndef __SIRF_CPU_H
#define __SIRF_CPU_H

#define MEMC_PHY_00_OFFSET              0x400
#define MEMC_PHY_00                     0x90000400
#define MEMC_PHY_DX0DQSTR_OFFSET        0x11d4
#define MEMC_PHY_DX0DQSTR               0x900011d4
#define MEMC_PHY_DX1DQSTR_OFFSET        0x1214
#define MEMC_PHY_DX1DQSTR               0x90001214
#define MEMC_PHY_DX2DQSTR_OFFSET        0x1254
#define MEMC_PHY_DX2DQSTR               0x90001254
#define MEMC_PHY_DX3DQSTR_OFFSET        0x1294
#define MEMC_PHY_DX3DQSTR               0x90001294
#define MEMC_PHY_PGCR_OFFSET            0x1008
#define MEMC_PHY_PGCR                   0x90001008
#define DENALI_CTL_00_OFFSET            0x0000
#define DENALI_CTL_00                   0x90000000

#ifdef CONFIG_ARCH_MARCO
#define CPU_IO_BRIDGE			0xC1000000
#else
#define CPU_IO_BRIDGE			0x80030000
#endif
#define CPUIOBRG_CTRL			0x00
#define CPUIOBRG_WRBE			0x04
#define CPUIOBRG_ADDR			0x08
#define CPUIOBRG_DATA			0x0c

#define SYS_PWRC_BASE			0x3000
#define PWRC_BASE_PHYS			(CPU_IO_BRIDGE + SYS_PWRC_BASE)
#define PWRC_PDN_CTRL			0x0
#define PWRC_PON_STATUS			0x4
#define PWRC_SCRATCH_PAD1		0x18
#define PWRC_SCRATCH_PAD3		0x20
#define PWRC_WARM_BOOT_BIT		0x1
#define PWRC_DRAM_HOLD_BIT		0x8
#define PWRC_PDN_START_BIT		0x1
#define PWRC_PDN_MODE_BIT		0x6

#define SIRFSOC_BOOT_STATUS		(SYS_PWRC_BASE + PWRC_SCRATCH_PAD3)
#define KERNEL_BOOTING			(1 << 0)
#define KERNEL_BOOTING_FAIL		(1 << 1)
#define RECOVERY_BOOTING		(1 << 2)
#define RECOVERY_BOOTING_FAIL		(1 << 3)
#define RECOVERY_MODE			(1 << 4)
#define RECOVERY_SECURE			(1 << 5)
#define MP_MODE_BOOT			(1 << 6)
#define RECOVERY_SECURE_FAIL		0x3c

#ifdef CONFIG_ARCH_MARCO
#define BOOTLOADER_ENTRY		0x40400000
#else
#define BOOTLOADER_ENTRY		0x00400000
#endif
#define BOOTLOADER_LOAD_ADRS		(BOOTLOADER_ENTRY - 0x800)
#define BOOTLOADER_STACK_TOP		(BOOTLOADER_ENTRY - 0x5000)

#ifdef CONFIG_ARCH_MARCO
#define SRAM_BASE			0xCA008000
#define ROM_RETURN_ADRS			(SRAM_BASE  - 0x400)
#define P_BOOTLOADER_LOAD_ADRS		(ROM_RETURN_ADRS + 0x4)
#define P_BOOTLOADER_LAUNCH_ADRS	(ROM_RETURN_ADRS + 0x8)
#else
#define SRAM_BASE			0xA8008000
#define ROM_RETURN_ADRS                        (SRAM_BASE + 0x20)
#define P_BOOTLOADER_LOAD_ADRS         (SRAM_BASE + 0x24)
#define P_BOOTLOADER_LAUNCH_ADRS       (SRAM_BASE + 0x28)
#endif

#endif
