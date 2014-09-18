/*
 * Copyright (C) 2014 Cambridge Silicon Radio Limited
 * Xianglong Du<Xianglong.Du@csr.com>
 *
 * SPDX-License-Identifier:    GPL-2.0+
 */


#ifdef CONFIG_ARCH_ATLAS7
#define CLKC_BASE				0x18620000
#define CLKC_REG(offset)		(CLKC_BASE + (offset))

#define CLKC_MEMPLL_AB_CTRL0	(CLKC_BASE + 0x8)
#define CLKC_MEMPLL_AB_CTRL1	(CLKC_BASE + 0xc)
#define CLKC_MEMPLL_AB_STATUS	(CLKC_BASE + 0x10)
#define CLKC_CPUPLL_AB_CTRL0	(CLKC_BASE + 0x24)
#define CLKC_CPUPLL_AB_CTRL1	(CLKC_BASE + 0x28)
#define CLKC_LEAF_CLK_EN5_SET	(CLKC_BASE + 0x500)

#define PLLOUT_EN1			0x00001000
#define ABPLL_BYP			0x00000010
#define ABPLL_RESET_EN		0x00000001
#define ALLCLK_EN			0xffffffff

#define CLKC_RSTC_STATUS		CLKC_REG(0x0314)
#define CLKC_ROOT_CLK_EN1_SET	CLKC_REG(0x0238)
#endif
