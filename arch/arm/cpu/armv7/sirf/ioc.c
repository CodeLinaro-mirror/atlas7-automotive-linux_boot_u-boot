/*
 * Functions for CSR IOC
 *
 * Copyright (c) 2014 Cambridge Silicon Radio Limited, a CSR plc group company.
 *
 * Licensed under GPLv2 or later.
 */

#include <common.h>
#include <asm/io.h>
#include <asm/arch/ioctop.h>

struct func_sel_reg {
	int			idx;
	u32			mask;
	unsigned		shift;
};

static struct func_sel_reg sirfsoc_ioc_reg_info[] = {
	{8, REG_8_SD_CMD_2_MASK, REG_8_SD_CMD_2_SHIFT},
	{8, REG_8_SD_DAT_2_0_MASK, REG_8_SD_DAT_2_0_SHIFT},
	{8, REG_8_SD_DAT_2_1_MASK, REG_8_SD_DAT_2_1_SHIFT},
	{8, REG_8_SD_DAT_2_2_MASK, REG_8_SD_DAT_2_2_SHIFT},
	{8, REG_8_SD_DAT_2_3_MASK, REG_8_SD_DAT_2_3_SHIFT},
	{8, REG_8_SD_CLK_2_MASK, REG_8_SD_CLK_2_SHIFT},
	{7, REG_7_SD_CD_B_2_MASK, REG_7_SD_CD_B_2_SHIFT},
	{7, REG_7_SD_VCC_ON_2_MASK, REG_7_SD_VCC_ON_2_SHIFT},
	{7, REG_7_SD_WP_B_2_MASK, REG_7_SD_WP_B_2_SHIFT}
};

static void sirfsoc_ioc_reg_clr(struct func_sel_reg reg)
{
	writel(reg.mask, SW_TOP_FUNC_SEL_REG_CLR(reg.idx));
}

static void sirfsoc_ioc_reg_set(struct func_sel_reg reg)
{
	writel((1 << reg.shift) & reg.mask
			, SW_TOP_FUNC_SEL_REG_SET(reg.idx));
}

void sirfsoc_ioc_set_func_sel(enum FUNC_CEL_OPTION opt)
{
	sirfsoc_ioc_reg_clr(sirfsoc_ioc_reg_info[opt]);
	sirfsoc_ioc_reg_set(sirfsoc_ioc_reg_info[opt]);
}
