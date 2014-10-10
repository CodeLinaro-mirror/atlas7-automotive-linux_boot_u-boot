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
#define CLKC_ROOT_CLK_EN0_SET	CLKC_REG(0x022c)
#define CLKC_LEAF_CLK_EN3_SET	CLKC_REG(0x04d0)

#define BIT(x) (1 << (x))

/* fields for register CLKC_ROOT_CLK_EN0_SET */
#define CLKC_ROOT_CLK_EN0_SET_AUDMSCM_KAS                             BIT(0)
#define CLKC_ROOT_CLK_EN0_SET_GNSS                                    BIT(1)
#define CLKC_ROOT_CLK_EN0_SET_GPU                                     BIT(2)
#define CLKC_ROOT_CLK_EN0_SET_G2D                                     BIT(3)
#define CLKC_ROOT_CLK_EN0_SET_JPENC                                   BIT(4)
#define CLKC_ROOT_CLK_EN0_SET_DISP0                                   BIT(5)
#define CLKC_ROOT_CLK_EN0_SET_DISP1                                   BIT(6)
#define CLKC_ROOT_CLK_EN0_SET_I2S                                     BIT(8)
#define CLKC_ROOT_CLK_EN0_SET_AUDMSCM_IO                              BIT(11)
#define CLKC_ROOT_CLK_EN0_SET_VDIFM_IO                                BIT(12)
#define CLKC_ROOT_CLK_EN0_SET_GNSSM_IO                                BIT(13)
#define CLKC_ROOT_CLK_EN0_SET_MEDIAM_IO                               BIT(14)
#define CLKC_ROOT_CLK_EN0_SET_BTM_IO                                  BIT(17)
#define CLKC_ROOT_CLK_EN0_SET_SDPHY01                                 BIT(18)
#define CLKC_ROOT_CLK_EN0_SET_SDPHY23                                 BIT(19)
#define CLKC_ROOT_CLK_EN0_SET_SDPHY45                                 BIT(20)
#define CLKC_ROOT_CLK_EN0_SET_SDPHY67                                 BIT(21)
#define CLKC_ROOT_CLK_EN0_SET_AUDMSCM_XIN                             BIT(22)
#define CLKC_ROOT_CLK_EN0_SET_NAND                                    BIT(27)
#define CLKC_ROOT_CLK_EN0_SET_GNSSM_RTCM_SEC                          BIT(28)
#define CLKC_ROOT_CLK_EN0_SET_CPUM_CPU                                BIT(29)
#define CLKC_ROOT_CLK_EN0_SET_GNSSM_XIN                               BIT(30)
#define CLKC_ROOT_CLK_EN0_SET_VIP                                     BIT(31)

/* fields for register CLKC_LEAF_CLK_EN3_SET */
#define CLKC_LEAF_CLK_EN3_SET_GMAC_RGMII_CLKEN                        BIT(0)
#define CLKC_LEAF_CLK_EN3_SET_GMAC_GMAC_CLKEN                         BIT(1)
#define CLKC_LEAF_CLK_EN3_SET_UART1_IO_CLKEN                          BIT(2)
#define CLKC_LEAF_CLK_EN3_SET_DMAC0_IO_CLKEN                          BIT(3)
#define CLKC_LEAF_CLK_EN3_SET_UART0_IO_CLKEN                          BIT(4)
#define CLKC_LEAF_CLK_EN3_SET_UART2_IO_CLKEN                          BIT(5)
#define CLKC_LEAF_CLK_EN3_SET_UART3_IO_CLKEN                          BIT(6)
#define CLKC_LEAF_CLK_EN3_SET_UART4_IO_CLKEN                          BIT(7)
#define CLKC_LEAF_CLK_EN3_SET_UART5_IO_CLKEN                          BIT(8)
#define CLKC_LEAF_CLK_EN3_SET_SPI1_IO_CLKEN                           BIT(9)
#define CLKC_LEAF_CLK_EN3_SET_GNSSM_GNSS_CLKEN                        BIT(10)
#define CLKC_LEAF_CLK_EN3_SET_CANBUS1_CAN_CLKEN                       BIT(12)
#define CLKC_LEAF_CLK_EN3_SET_GNSSM_DAPA_R_NOC_CLKEN                  BIT(13)
#define CLKC_LEAF_CLK_EN3_SET_THGNSSM_IO_CLKEN                        BIT(14)
#define CLKC_LEAF_CLK_EN3_SET_CCSEC_SEC_CLKEN                         BIT(15)
#define CLKC_LEAF_CLK_EN3_SET_CCPUB_SEC_CLKEN                         BIT(16)

#endif
