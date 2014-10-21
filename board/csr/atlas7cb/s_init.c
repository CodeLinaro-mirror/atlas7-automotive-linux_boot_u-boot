#include <common.h>
#include <asm/utils.h>
#include <asm/io.h>
#include <asm/arch/clkc.h>
#include <asm/arch/ddrphy.h>
#include <asm/arch/upctl.h>
#include <asm/arch/cpurtc_io.h>
#include <asm/arch/pwrc.h>

#define                        SCTL_INIT           (0x0)
#define                        SCTL_CFG            (0x1)
#define                        SCTL_GO             (0x2)
#define                        SCTL_SLEEP          (0x3)
#define                        SCTL_WAKEUP         (0x4)
#define                        STAT_INIT_MEM       (0x0)
#define                        STAT_CONFIG         (0x1)
#define                        STAT_ACESS          (0x3)
#define                        STAT_LOW_POWER      (0x5)

#define DDR_2T_EN    0

#define CL          11
#define AL           0

#define tREFI     7800
#define tFAW     40000
#define tWR      15000
#define tRC      48750
#define tRP      13750
#define tRAS     35000
#define tRCD     13750
#define tRRD      7500
#define tRRDn        4
#define tWTR      7500
#define tWTRn        4
#define tRTP      7500
#define tRTPn        4
#define tMRDn        4
#define tRFC    350000
#define tDLLKn     512
#define tXP       6000
#define tXPn         3
#define tXPDLL   24000
#define tXPDLLn     10
#define tZQCS    80000
#define tZQCSn      64
#define tZQINIT 640000
#define tZQINITn   512
#define tZQOPER 320000
#define tZQOPERn   256
#define tCKSRE   10000
#define tCKSREn      5
#define tCKSRX   10000
#define tCKSRXn      5
#define tCKE      5000
#define tCKEn        3
#define tMOD     15000
#define tMODn       12

#define modify_reg(a, and_value, or_value) { \
	writel((readl(a) & and_value) | or_value, a); \
}

#define poll_reg(a, m, v, l, e) { \
	unsigned int wd = l; \
	while ((readl(a)&m) != (v&m)) { \
		if (--wd == 0) { \
			return e; \
		} \
	} \
}

#define WAIT_PGSR0_IDONE(error_code) { \
	__udelay(1); \
	poll_reg(ATLAS7_MEMC_PHY_PGSR0, 1, 1, 100000, error_code); \
	poll_reg(ATLAS7_MEMC_PHY_PGSR0, 0x0ff00000, 0, 1, (0xeeee0000 | \
		((readl(ATLAS7_MEMC_PHY_PGSR0)>>20)&0xff))); \
}

#define tZQCL   (max(tZQINIT, tZQOPER))
#define tZQCLn  (max(tZQINITn, tZQOPERn))


static unsigned int cycles(unsigned int time_in_ps, unsigned int freq_in_16mhz)
{
	int o;
	unsigned int c;
	o = 0;

	while (time_in_ps > 333000) {
		o++;
		time_in_ps = (unsigned int)((time_in_ps + 1) >> 1);
	}

	c = (unsigned
	     int)(((unsigned long int)time_in_ps *
		   (unsigned long int)freq_in_16mhz + 15999999) / 16000000);

	while (o) {
		c *= 2;
		o--;
	}
	return c;
}


static int ddr_freq_set(unsigned int target_ddr_freq, unsigned int xtal_freq)
{
	unsigned int Fout;
	int divq;
	unsigned int Fvco;
	unsigned int divr;
	int divf;
	unsigned int final_ddr_freq_x16;

	Fout = target_ddr_freq >> 1;
	divq = log_2_n_round_up((unsigned int)(3600 / Fout));
	if ((divq < 1) || (divq > 5))
		return 0xee100000;

	Fvco = Fout << divq;
	divr = 0;
	divf = (int)(Fvco * (divr + 1) / (xtal_freq) / 2 - 1);
	if (divf > 511)
		divf = 511;
	if (divf < 0)
		divf = 0;
	writel(divf | (divr << 16), CLKC_MEMPLL_AB_FREQ);
	writel((1 << 12) | (divq << 0) | 0x110, CLKC_MEMPLL_AB_CTRL1);

	modify_reg(CLKC_MEMPLL_AB_CTRL0, ~0x00000010, 0);
	modify_reg(CLKC_MEMPLL_AB_CTRL0, 0xffffffff, 1);

	Fvco = xtal_freq * (divf + 1) * 2 / (divr + 1);
	final_ddr_freq_x16 = Fvco << (5 - divq);

	poll_reg(CLKC_MEMPLL_AB_STATUS, 1, 1, 100000, -1);

	return final_ddr_freq_x16;
}


static int ddr_freq_set_600_26(void)
{
	unsigned int Fout;
	int divq;
	unsigned int Fvco;
	unsigned int divr;
	int divf;
	unsigned int final_ddr_freq_x16;
	unsigned int target_ddr_freq;
	unsigned int xtal_freq;

	target_ddr_freq = 600;
	xtal_freq = 26;
	Fout = 300; /* fout=target_ddr_freq >> 1 */;
	divq = 4; /*  log_2_n_round_up(12);  4*/
	if ((divq < 1) || (divq > 5))
		return 0xee100000;

	Fvco = Fout << divq; /* 300*16=4800 */
	divr = 0;
	divf = 91; /* (Fvco  / (26) / 2 - 1) */
	if (divf > 511)
		divf = 511;
	if (divf < 0)
		divf = 0;
	writel(divf | (divr << 16), CLKC_MEMPLL_AB_FREQ);
	writel((1 << 12) | (divq << 0) | 0x110, CLKC_MEMPLL_AB_CTRL1);

	modify_reg(CLKC_MEMPLL_AB_CTRL0, ~0x00000010, 0);
	modify_reg(CLKC_MEMPLL_AB_CTRL0, 0xffffffff, 1);
	/* xtal_freq * (divf + 1) * 2 / (divr + 1); */
	Fvco = xtal_freq * (divf + 1) * 2;
	final_ddr_freq_x16 = Fvco << (5 - divq);

	poll_reg(CLKC_MEMPLL_AB_STATUS, 1, 1, 100000, -1);

	return final_ddr_freq_x16;
}


/*
 * TODO: figure out the ddr controller setting sequence
 * and split into sub functions.
 */

static int ddr_init(unsigned int ddr_freq_x16, unsigned int apb_freq)
{
	int ddr_retention;

	int cas_write_latency;
	int cas_latency;

	int tFAW_cycles;
	int tWR_cycles;
	int tRP_cycles;
	int tRAS_cycles;

	int tRCD_cycles;
	int tRFC_cycles;
	int tRRD_cycles;
	int tWTR_cycles;
	int tRTP_cycles;
	int tXP_cycles;
	int tXPDLL_cycles;
	int tZQCS_cycles;
	int tZQCL_cycles;
	int tCKSRE_cycles;
	int tCKSRX_cycles;
	int tCKE_cycles;
	int tMOD_cycles;

	int tRC_cycles;

	int tfaw_cfg;
	int tfaw_cfg_offset;
	int cas_latency_code;
	int write_recovery_code;
	int mode_register_0;
	int mode_register_1;
	int write_latency;
	int read_latency;
	int cas_write_latency_code;
	int mode_register_2;
	int mode_register_3;
	int ret;
	unsigned int val;

	ddr_retention = 0;
	cas_write_latency = (ddr_freq_x16 <= (400 << 4)) ? 5 :
	    (ddr_freq_x16 <= (533 << 4)) ? 6 :
	    (ddr_freq_x16 <= (666 << 4)) ? 7 :
	    (ddr_freq_x16 <= (800 << 4)) ? 8 :
	    (ddr_freq_x16 <= (934 << 4)) ? 9 :
	    (ddr_freq_x16 <= (1069 << 4)) ? 10 :
	    (ddr_freq_x16 <= (1200 << 4)) ? 11 :
	    (ddr_freq_x16 <= (1333 << 4)) ? 12 : 0;
	cas_latency = (cas_write_latency == 5) ? 6 :
	    (cas_write_latency == 6) ? 8 :
	    (cas_write_latency == 7) ? 10 :
	    (cas_write_latency == 8) ? 11 :
	    (cas_write_latency == 9) ? 13 : (cas_write_latency == 10) ? 14 : 0;

	tFAW_cycles = cycles(tFAW, ddr_freq_x16);
	tWR_cycles = cycles(tWR, ddr_freq_x16);
	tRP_cycles = cycles(tRP, ddr_freq_x16);
	tRAS_cycles = cycles(tRAS, ddr_freq_x16);

	tRCD_cycles = cycles(tRCD, ddr_freq_x16);
	tRFC_cycles = cycles(tRFC, ddr_freq_x16);
	 tRRD_cycles = max(cycles(tRRD, ddr_freq_x16), tRRDn);
	tWTR_cycles = max(cycles(tWTR, ddr_freq_x16), tWTRn);
	tRTP_cycles = max(cycles(tRTP, ddr_freq_x16), tRTPn);
	tXP_cycles = max(cycles(tXP, ddr_freq_x16), tXPn);
	tXPDLL_cycles = max(cycles(tXPDLL, ddr_freq_x16), tXPDLLn);
	tZQCS_cycles = max(cycles(tZQCS, ddr_freq_x16), tZQCSn);
	tZQCL_cycles = max(cycles(tZQCL, ddr_freq_x16), tZQCLn);
	tCKSRE_cycles = max(cycles(tCKSRE, ddr_freq_x16), tCKSREn);
	tCKSRX_cycles = max(cycles(tCKSRX, ddr_freq_x16), tCKSRXn);
	tCKE_cycles = max(cycles(tCKE, ddr_freq_x16), tCKEn);
	tMOD_cycles = max(cycles(tMOD, ddr_freq_x16), tMODn);

	tRC_cycles = tRP_cycles + tRAS_cycles;

	tfaw_cfg = 0;
	tfaw_cfg_offset = 4 * tRRD_cycles - tFAW_cycles;

	while (tfaw_cfg_offset < 0) {
		tfaw_cfg++;
		tfaw_cfg_offset += tRRD_cycles;
	}
	if (tFAW_cycles != ((4 + tfaw_cfg) * tRRD_cycles - tfaw_cfg_offset)) {
		ret = 0xee700000 | (tfaw_cfg << 8) | tfaw_cfg_offset;
		return ret;
	}

	if (tWR_cycles < 5)
		tWR_cycles = 5;
	if ((tWR_cycles > 8) && (tWR_cycles & 1))
		tWR_cycles++;
	if (tWR_cycles > 16)
		return 0xee800000;

	if (tRCD_cycles > cas_latency)
		return 0xee810000;
	tRCD_cycles = cas_latency;

	cas_latency_code = cas_latency - 4;
	write_recovery_code =
	    (tWR_cycles < 8) ? (tWR_cycles - 4) : ((tWR_cycles >> 1) & 7);
	mode_register_0 =
	    0x100 | (write_recovery_code << 9) | ((cas_latency_code & 8) >> 1) |
	    ((cas_latency_code & 7) << 4);
	mode_register_1 = 0x06;
	write_latency = cas_write_latency + AL;
	read_latency = cas_latency + AL;
	cas_write_latency_code = cas_write_latency - 5;
	mode_register_2 = cas_write_latency_code << 3;
	mode_register_3 = 0x0;

	writel(0xb, CLKC_RSTC_UNIT_SW_RST5_CLR);
	__udelay(1);
	writel(0x7, CLKC_LEAF_CLK_EN5_CLR);
	__udelay(1);
	writel(0xb, CLKC_RSTC_UNIT_SW_RST5_SET);
	__udelay(1);
	writel(0x7, CLKC_LEAF_CLK_EN5_SET);

#if DDR_8BITS
	writel(0x0, ATLAS7_MEMC_PHY_DX1GCR);
	writel((1 << 2), DDRM_SB_MAIN_SIDEBANDMANAGER_FLAGOUTSET0);
	writel(2, UPCTL_DATA_T_MAIN_SCHEDULER_DDRCONF);
	writel(1, ATLAS7_MEMC_PPCFG);
#endif

	modify_reg(ATLAS7_MEMC_PHY_DSGCR, 0xffffffff, (1 << 18));

	writel(((apb_freq + 1) << 21) | ((4 * apb_freq + 1) << 6) |
			 (16 << 0), ATLAS7_MEMC_PHY_PTR0);
	writel(((100 * apb_freq + 1) << 16) |
		 ((3 * apb_freq + 1) << 0), ATLAS7_MEMC_PHY_PTR1);
	modify_reg(ATLAS7_MEMC_PHY_DCR, 0xffffffff, (DDR_2T_EN << 28));
	writel(mode_register_0, ATLAS7_MEMC_PHY_MR0);
	writel(mode_register_1, ATLAS7_MEMC_PHY_MR1);
	writel(mode_register_2, ATLAS7_MEMC_PHY_MR2);
	writel(mode_register_1, ATLAS7_MEMC_PHY_MR3);
	writel((tRC_cycles << 26) | (tRRD_cycles << 22) |
		  (tRAS_cycles << 16) | (tRCD_cycles << 12) |
		  (tRP_cycles << 8) | (tWTR_cycles << 4) |
		 (tRTP_cycles << 0), ATLAS7_MEMC_PHY_DTPR0);
	writel(0x71234000, ATLAS7_MEMC_PHY_DTAR0);
	writel(0x71234008, ATLAS7_MEMC_PHY_DTAR1);
	writel(0x71234010, ATLAS7_MEMC_PHY_DTAR2);
	writel(0x71234018, ATLAS7_MEMC_PHY_DTAR3);
	modify_reg(ATLAS7_MEMC_PHY_DTCR, 0xf0ffffff, 0x01000000);

	WAIT_PGSR0_IDONE(0xee100000);
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x40001);
	WAIT_PGSR0_IDONE(0xee110000);

	writel(cycles(1000000 / 2, ddr_freq_x16), ATLAS7_MEMC_TOGCNT1U);
	writel(cycles(100000 / 2, ddr_freq_x16), ATLAS7_MEMC_TOGCNT100N);
	writel(200, ATLAS7_MEMC_TINIT);
	writel(500, ATLAS7_MEMC_TRSTH);

	val =  0x00000021 | (DDR_2T_EN << 3);
	val |= tfaw_cfg << 18;
	writel(val, ATLAS7_MEMC_MCFG);
	modify_reg(ATLAS7_MEMC_MCFG1, 0xffffffff, (tfaw_cfg_offset << 8));

	writel(2, ATLAS7_MEMC_DFITCTRLDELAY);
	writel(1, ATLAS7_MEMC_DFITPHYWRDATA);
	writel((write_latency & 1) ? ((write_latency - 3) >> 1)
		  : ((write_latency - 4) >> 1), ATLAS7_MEMC_DFITPHYWRLAT);
	writel((read_latency & 1) ? ((read_latency - 3) >> 1) :
		 ((read_latency - 4) >> 1), ATLAS7_MEMC_DFITRDDATAEN);
	writel(15, ATLAS7_MEMC_DFITPHYRDLAT);
	writel(2, ATLAS7_MEMC_DFITDRAMCLKDIS);
	writel(2, ATLAS7_MEMC_DFITDRAMCLKEN);

	writel(1, ATLAS7_MEMC_DFISTCFG1);
	val = (3 << 28) | (1 << 24) | (7 << 16);
	val |= (3 << 12) | (1 << 8) | (3<<4) | (1 << 0);
	writel(val, ATLAS7_MEMC_DFILPCFG0);

	writel(0x1, ATLAS7_MEMC_POWCTL);
	poll_reg(ATLAS7_MEMC_POWSTAT, 1, 1, 100000, -1);

	writel((int)(tREFI / 100), ATLAS7_MEMC_TREFI);
	writel(tMRDn, ATLAS7_MEMC_TMRD);
	writel(tRFC_cycles, ATLAS7_MEMC_TRFC);
	writel(tRP_cycles, ATLAS7_MEMC_TRP);
	writel(2, ATLAS7_MEMC_TRTW);
	writel(AL, ATLAS7_MEMC_TAL);
	writel(cas_latency, ATLAS7_MEMC_TCL);
	writel(cas_write_latency, ATLAS7_MEMC_TCWL);
	writel(tRAS_cycles, ATLAS7_MEMC_TRAS);
	writel(tRC_cycles, ATLAS7_MEMC_TRC);
	writel(tRCD_cycles, ATLAS7_MEMC_TRCD);
	writel(tRRD_cycles, ATLAS7_MEMC_TRRD);
	writel(tRTP_cycles, ATLAS7_MEMC_TRTP);
	writel(tWR_cycles, ATLAS7_MEMC_TWR);
	writel(tWTR_cycles, ATLAS7_MEMC_TWTR);
	writel(tDLLKn, ATLAS7_MEMC_TEXSR);
	writel(tXP_cycles, ATLAS7_MEMC_TXP);
	writel(tXPDLL_cycles, ATLAS7_MEMC_TXPDLL);
	writel(tZQCL_cycles, ATLAS7_MEMC_TZQCL);
	writel(tZQCS_cycles, ATLAS7_MEMC_TZQCS);
	writel(10, ATLAS7_MEMC_TZQCSI);
	writel(1, ATLAS7_MEMC_TDQS);
	writel(tCKSRE_cycles, ATLAS7_MEMC_TCKSRE);
	writel(tCKSRX_cycles, ATLAS7_MEMC_TCKSRX);
	writel(tCKE_cycles, ATLAS7_MEMC_TCKE);
	writel(tMOD_cycles, ATLAS7_MEMC_TMOD);
	writel(cycles(100000, ddr_freq_x16), ATLAS7_MEMC_TRSTL);
	writel(0, ATLAS7_MEMC_TMRR);
	writel(tCKE_cycles + 1, ATLAS7_MEMC_TCKESR);
	writel(0, ATLAS7_MEMC_TDPD);
	val =  cycles(tREFI * 1000, ddr_freq_x16) - 32;
	writel(val, ATLAS7_MEMC_TREFI_MEM_DDR3);

	modify_reg(ATLAS7_MEMC_SCFG, 0xffffffff, 0x1);

	if (ddr_retention) {
		writel(0x5006314A, ATLAS7_MEMC_PHY_ZQ0CR0);

		writel(SCTL_CFG, ATLAS7_MEMC_SCTL);
		poll_reg(ATLAS7_MEMC_STAT, 0x07, STAT_CONFIG,
			 10000, 0xee500000);
		writel(SCTL_GO, ATLAS7_MEMC_SCTL);
		poll_reg(ATLAS7_MEMC_STAT, 0x07, STAT_ACESS, 10000, -1);
		writel(SCTL_SLEEP, ATLAS7_MEMC_SCTL);
		poll_reg(ATLAS7_MEMC_STAT, 0x07, STAT_LOW_POWER,
			 10000, 0xee520000);
		poll_reg(ATLAS7_MEMC_STAT, 0x70, 0x40, 1, -1);

		writel(PWRC_PDN_CTRL_CLR, CPURTCIOBG_ADDR);
		writel(0x8, CPURTCIOBG_DATA);
		writel((0xF << 4) | 1, CPURTCIOBG_WRBE);
		writel(1, CPURTCIOBG_CTRL);
		poll_reg(CPURTCIOBG_CTRL, 1, 0, 1000, -1);

		writel(0x4006314A, ATLAS7_MEMC_PHY_ZQ0CR0);

		writel(0x40001, ATLAS7_MEMC_PHY_PIR);
		WAIT_PGSR0_IDONE(0xee130000);

		writel(SCTL_WAKEUP, ATLAS7_MEMC_SCTL);
		poll_reg(ATLAS7_MEMC_STAT, 0x07, STAT_ACESS, 10000, -1);
	}

	if (!(ddr_retention)) {
		writel((1 << 31) | (1 << 20) | (2 << 17) |
		  (mode_register_2 << 4) | 3, ATLAS7_MEMC_MCMD);
		poll_reg(ATLAS7_MEMC_MCMD, 0x80000000, 0, 100, -1);

		writel((1 << 31) | (1 << 20) | (3 << 17) |
		  (mode_register_3 << 4) | 3, ATLAS7_MEMC_MCMD);
		poll_reg(ATLAS7_MEMC_MCMD, 0x80000000, 0, 100, -1);

		writel((1 << 31) | (1 << 20) | (1 << 17) |
		  (mode_register_1 << 4) | 3, ATLAS7_MEMC_MCMD);
		poll_reg(ATLAS7_MEMC_MCMD, 0x80000000, 0, 100, -1);

		writel((1 << 31) | (1 << 20) | (0 << 17) |
		  (mode_register_0 << 4) | 3, ATLAS7_MEMC_MCMD);
		poll_reg(ATLAS7_MEMC_MCMD, 0x80000000, 0, 100, -1);

		writel((1 << 31) | (1 << 20) | 5, ATLAS7_MEMC_MCMD);
		poll_reg(ATLAS7_MEMC_MCMD, 0x80000000, 0, 100, -1);

		writel(SCTL_CFG, ATLAS7_MEMC_SCTL);
		poll_reg(ATLAS7_MEMC_STAT, 0xf, STAT_CONFIG, 100, -1);

		writel(SCTL_GO, ATLAS7_MEMC_SCTL);
		poll_reg(ATLAS7_MEMC_STAT, 0xf, STAT_ACESS, 100, -1);
	}

	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x0401);
	WAIT_PGSR0_IDONE(0xee150000);
	return 0;
}

static void s_clock_init(void)
{
	u32 divr, divf;
	u32 val;

	/* set cpupll  divider value to support 800Mhz */
	divr = 1;
	divf = 122;
	writel((divr << CLKC_CPUPLL_AB_FREQ_DIVR_SHIFT) |
		 (divf << CLKC_CPUPLL_AB_FREQ_DIVF_SHIFT), CLKC_CPUPLL_AB_FREQ);
	modify_reg(CLKC_CPUPLL_AB_CTRL0, ~(CLKC_CPUPLL_AB_CTRL0_SSE), 0);
	modify_reg(CLKC_CPUPLL_AB_CTRL1, ~(CLKC_CPUPLL_AB_CTRL1_DIVQ1_MASK), 2);
	modify_reg(CLKC_CPUPLL_AB_CTRL1, ~(0), CLKC_CPUPLL_AB_CTRL1_ENABLE1);
	modify_reg(CLKC_CPUPLL_AB_CTRL0, ~(0), CLKC_CPUPLL_AB_CTRL0_RSB);

	poll_reg(CLKC_CPUPLL_AB_STATUS, 0x1, 0x1, 1000, -1);
	writel(4, CLKC_CPU_CLK_SEL);

	writel(CLKC_ROOT_CLK_EN0_SET_SDPHY01 |
		  CLKC_ROOT_CLK_EN0_SET_MEDIAM_IO |
		  CLKC_ROOT_CLK_EN0_SET_VDIFM_IO, CLKC_ROOT_CLK_EN0_SET);
	writel(CLKC_LEAF_CLK_EN2_SET_SYS2PCI_IO_CLKEN |
		  CLKC_LEAF_CLK_EN2_SET_PCIARB_IO_CLKEN |
		  CLKC_LEAF_CLK_EN2_SET_SDIO23_IO_CLKEN |
		  CLKC_LEAF_CLK_EN2_SET_SDIO23_SDPHY23_CLKEN,
		  CLKC_LEAF_CLK_EN2_SET);
	writel(CLKC_LEAF_CLK_EN4_SET_SDIO01_IO_CLKEN |
		  CLKC_LEAF_CLK_EN4_SET_SYS2PCI2_IO_CLKEN |
		  CLKC_LEAF_CLK_EN4_SET_SDIO01_SDPHY01_CLKEN,
		 CLKC_LEAF_CLK_EN4_SET);


}

void s_init(void)
{
	s_clock_init();
	ddr_init(ddr_freq_set_600_26(), 200);
}
