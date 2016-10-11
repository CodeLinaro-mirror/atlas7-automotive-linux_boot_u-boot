/*
 * Copyright (c) 2016, The Linux Foundation. All rights reserved.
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
#include <asm/io.h>

#define SEC_DXH_TRNG_VALID 0x18240110
#define SEC_DXH_EHR_DATA_0 0x18240114
#define SEC_DXH_RND_SOURCE_ENABLE 0x1824012c
#define SEC_DXH_TRNG_DEBUG_CONTROL 0x18240138
#define SEC_DXH_RNG_SW_RESET 0x18240140
#define SEC_DXH_RNG_CLK_ENABLE 0x182401c4

unsigned long __stack_chk_guard = 0x000a0dff;

inline void rng_setup(void)
{
	writel(1, SEC_DXH_RNG_SW_RESET);
	writel(1, SEC_DXH_RNG_CLK_ENABLE);
	writel(0xe, SEC_DXH_TRNG_DEBUG_CONTROL);
	writel(1, SEC_DXH_RND_SOURCE_ENABLE);
}

inline void __stack_chk_guard_setup(void)
{
	int valid = 0;
	int i;
	for (i = 0; i < 100000000; i++) {
		valid = readl(SEC_DXH_TRNG_VALID);
		if (valid) {
			__stack_chk_guard  = readl(SEC_DXH_EHR_DATA_0);
			break;
		}
	}
}

void __stack_chk_fail(void)
{
	panic("u-boot stack is corrupted\r\n");
}
