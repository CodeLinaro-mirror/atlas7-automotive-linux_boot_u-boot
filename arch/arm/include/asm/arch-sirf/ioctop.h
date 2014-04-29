/*
 * Copyright (C) 2014 Cambridge Silicon Radio Limited
 * Xianglong Du<Xianglong.Du@csr.com>
 *
 * SPDX-License-Identifier:    GPL-2.0+
 */


#ifndef __SIRF_IOCTOP_H
#define __SIRF_IOCTOP_H

#ifdef CONFIG_ARCH_ATLAS7

#define IOC_TOP_BASE				0x17400000
#define SW_TOP_FUNC_SEL_REG_SET(idx)		(IOC_TOP_BASE + 0x80 + idx * 8)
#define SW_TOP_FUNC_SEL_REG_CLR(idx)		(IOC_TOP_BASE + 0x84 + idx * 8)

/* SW_TOP_FUNC_SEL_7_REG_SET.sd_cd_b_2
 * - sets function_select bits of SD_CD_B_2 pad
 * sets function_select bits of SD_CD_B_2 pad
 * 000 : gpio0[27]
 * 001 : sd.sd_cd_b_2 */
#define REG_7_SD_CD_B_2_SHIFT			0
#define REG_7_SD_CD_B_2_WIDTH			3
#define REG_7_SD_CD_B_2_MASK			0x00000007
#define REG_7_SD_CD_B_2_INV_MASK		0xFFFFFFF8
#define REG_7_SD_CD_B_2_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_7_REG_SET.sd_vcc_on_2
 * - sets function_select bits of SD_VCC_ON_2 pad
 * sets function_select bits of SD_VCC_ON_2 pad
 * 000 : gpio0[28]
 * 001 : sd.sd_vcc_on_2 */
#define REG_7_SD_VCC_ON_2_SHIFT			8
#define REG_7_SD_VCC_ON_2_WIDTH			3
#define REG_7_SD_VCC_ON_2_MASK			0x00000700
#define REG_7_SD_VCC_ON_2_INV_MASK		0xFFFFF8FF
#define REG_7_SD_VCC_ON_2_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_7_REG_SET.sd_wp_b_2
 * - sets function_select bits of SD_WP_B_2 pad
 * sets function_select bits of SD_WP_B_2 pad
 * 000 : gpio0[29]
 * 001 : sd.sd_wp_b_2 */
#define REG_7_SD_WP_B_2_SHIFT			4
#define REG_7_SD_WP_B_2_WIDTH			3
#define REG_7_SD_WP_B_2_MASK			0x00000070
#define REG_7_SD_WP_B_2_INV_MASK		0xFFFFFF8F
#define REG_7_SD_WP_B_2_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_8_REG_SET.sd_cmd_2
 * - sets function_select bits of SD_CMD_2 pad
 * sets function_select bits of SD_CMD_2 pad
 * 001 : sd.sd_cmd_2 */
#define REG_8_SD_CMD_2_SHIFT			4
#define REG_8_SD_CMD_2_WIDTH			3
#define REG_8_SD_CMD_2_MASK			0x00000070
#define REG_8_SD_CMD_2_INV_MASK			0xFFFFFF8F
#define REG_8_SD_CMD_2_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_8_REG_CLR.sd_dat_2_0
 * - clears function_select bits of SD_DAT_2_0 pad
 * clears function_select bits of SD_DAT_2_0 pad
 * 001 : sd.sd_dat_2_0 */
#define REG_8_SD_DAT_2_0_SHIFT			8
#define REG_8_SD_DAT_2_0_WIDTH			3
#define REG_8_SD_DAT_2_0_MASK			0x00000700
#define REG_8_SD_DAT_2_0_INV_MASK		0xFFFFF8FF
#define REG_8_SD_DAT_2_0_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_8_REG_CLR.sd_dat_2_1
 * - clears function_select bits of SD_DAT_2_1 pad
 * clears function_select bits of SD_DAT_2_1 pad
 * 001 : sd.sd_dat_2_1 */
#define REG_8_SD_DAT_2_1_SHIFT			12
#define REG_8_SD_DAT_2_1_WIDTH			3
#define REG_8_SD_DAT_2_1_MASK			0x00007000
#define REG_8_SD_DAT_2_1_INV_MASK		0xFFFF8FFF
#define REG_8_SD_DAT_2_1_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_8_REG_SET.sd_dat_2_2
 * - sets function_select bits of SD_DAT_2_2 pad
 * sets function_select bits of SD_DAT_2_2 pad
 * 001 : sd.sd_dat_2_2 */
#define REG_8_SD_DAT_2_2_SHIFT			16
#define REG_8_SD_DAT_2_2_WIDTH			3
#define REG_8_SD_DAT_2_2_MASK			0x00070000
#define REG_8_SD_DAT_2_2_INV_MASK		0xFFF8FFFF
#define REG_8_SD_DAT_2_2_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_8_REG_SET.sd_dat_2_3
 * - sets function_select bits of SD_DAT_2_3 pad
 * sets function_select bits of SD_DAT_2_3 pad
 * 001 : sd.sd_dat_2_3 */
#define REG_8_SD_DAT_2_3_SHIFT			20
#define REG_8_SD_DAT_2_3_WIDTH			3
#define REG_8_SD_DAT_2_3_MASK			0x00700000
#define REG_8_SD_DAT_2_3_INV_MASK		0xFF8FFFFF
#define REG_8_SD_DAT_2_3_HW_DEFAULT		0x0

/* SW_TOP_FUNC_SEL_8_REG_SET.sd_clk_2
 * - sets function_select bits of SD_CLK_2 pad
 * sets function_select bits of SD_CLK_2 pad
 * 001 : sd.sd_clk_2 */
#define REG_8_SD_CLK_2_SHIFT			0
#define REG_8_SD_CLK_2_WIDTH			3
#define REG_8_SD_CLK_2_MASK			0x00000007
#define REG_8_SD_CLK_2_INV_MASK			0xFFFFFFF8
#define REG_8_SD_CLK_2_HW_DEFAULT		0x0

enum FUNC_CEL_OPTION {
	REG_8_SD_CMD_2 = 0,
	REG_8_SD_DATA_2_0 = 1,
	REG_8_SD_DATA_2_1 = 2,
	REG_8_SD_DATA_2_2 = 3,
	REG_8_SD_DATA_2_3 = 4,
	REG_8_SD_CLK_2 = 5,
	REG_7_SD_CD_B_2 = 6,
	REG_7_SD_VCC_ON_2 = 7,
	REG_7_SD_WP_B_2 = 8
};

#endif /* CONFIG_ARCH_ALTAS7 */

#endif
