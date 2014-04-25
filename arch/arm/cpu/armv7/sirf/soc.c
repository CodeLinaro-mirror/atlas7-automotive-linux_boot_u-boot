/*
 * Functions for CSR SOC
 *
 * Copyright (c) 2012 Cambridge Silicon Radio Limited, a CSR plc group company.
 *
 * Licensed under GPLv2 or later.
 */

#include <common.h>
#include <asm/io.h>
#include <asm/arch/timer.h>
#include <asm/system.h>

DECLARE_GLOBAL_DATA_PTR;

#ifndef CONFIG_SYS_DCACHE_OFF
void enable_caches(void)
{
	u32 *remap_table = NULL;
	u32 i;
	enum dcache_option option;
	u32 *page_table = (u32 *)gd->arch.tlb_addr;

	/* Enable D-cache. I-cache is already enabled in start.S */
	dcache_enable();

#ifdef CONFIG_SIRF_NANDDISK
	u32 nd_min_addr, nd_max_addr;
	nd_min_addr = CONFIG_NANDDISK_ENTRY_PADDR;
	nd_max_addr = CONFIG_NANDDISK_ENTRY_PADDR + CONFIG_NANDDISK_CODE_SIZE;
#endif
	/* remap for nanddisk firmware and usb data buffer */
	debug("page table is at 0x%p!\n", page_table);
	debug("remap 0x%x to 0x%x with size 0x%x!\n",
	      KERNEL_MEM_BASE, PHYS_DRAM_BASE, PHYS_DRAM_SIZE);

	remap_table = page_table + (KERNEL_MEM_BASE >> 20);

	/* flush cache for remap */
	flush_dcache_all();

	/*
	 * translation table entry
	 * bit[20~31]: section base address
	 * bit[10~11..15]: read/write, at any privilege level
	 * bit[2~3]: uncacheable and unbufferable
	 * bit[0~1]: section
	 *
	 * nanddisk need cacheable memory for good performance
	 */


	for (i = 0; i < PHYS_DRAM_SIZE >> 20; i++) {
#ifdef CONFIG_SIRF_NANDDISK
		if (i >= (nd_min_addr >> 20) && i < (nd_max_addr) >> 20)
			option = DCACHE_WRITEBACK;
		else
#endif
			option = DCACHE_OFF;

		remap_table[i] = (((PHYS_DRAM_BASE >> 20) + i) << 20) |
					(3 << 10) | option;
	}

	debug("remap is ok!\n");

	/* Invalidate entire unified TLB */
	asm volatile ("mcr p15, 0, %0, c8, c7, 0" : : "r" (0));
	/* Invalidate entire data TLB */
	asm volatile ("mcr p15, 0, %0, c8, c6, 0" : : "r" (0));
	/* Invalidate entire instruction TLB */
	asm volatile ("mcr p15, 0, %0, c8, c5, 0" : : "r" (0));
	/* Full system DSB - make sure that the invalidation is complete */
	asm volatile ("dsb");
	/* Full system ISB - make sure the instruction stream sees it */
	asm volatile ("isb");

	invalidate_icache_all();
}
#endif

void sirfsoc_set_watchdog(u32 timeout, int enable)
{
	u32 timeout_ticks = timeout * 1000000;
	writel(timeout_ticks, TIMER_MATCH_5);
#ifdef CONFIG_ARCH_MARCO
	writel(enable << 1, TIMER_32COUNTER_5_CTRL);
#else
	writel((enable << SIRFSOC_TIMER_WDT_INDEX), TIMER_INT_EN);
#endif
	writel(enable, TIMER_WATCHDOG_EN);
}

#ifdef CONFIG_KERNEL_BACKUP
void arch_preboot_os(void)
{
	sirfsoc_set_watchdog(CONFIG_BOOT_TIMEOUT, 1);
}
#endif
