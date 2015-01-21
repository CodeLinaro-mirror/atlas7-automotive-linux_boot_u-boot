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

#define DDR_2T_EN    1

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
#define tWLMRDn             40
#define tWLO              7500
#define tCCDn                4
#define tDLLKn             512
#define tXS       (tRFC+10000)
#define tXSn                 5
#define tXSDLLn         tDLLKn
#define tZQCL   (max(tZQINIT, tZQOPER))
#define tZQCLn  (max(tZQINITn, tZQOPERn))
#define SPARE	0
#define tRTWn   (SPARE ? 1 : 0)

#define PWRC_SCRATCH_PAD8  0x188D001C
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
		   (unsigned long int)freq_in_16mhz + 15999999) >> 24);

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


static int ddr_freq_set_26(void)
{
	unsigned int Fout;
	int divq;
	unsigned int Fvco;
	unsigned int divr;
	int divf;
	unsigned int final_ddr_freq_x16;
	unsigned int target_ddr_freq;
	unsigned int xtal_freq;

	xtal_freq = 26;
#ifdef ATLAS7_DDR_800MHZ
	Fout = 400;
#else
	Fout = 300; /* fout=target_ddr_freq >> 1 */
#endif
	divq = 3; /*  log_2_n_round_up(12);  4*/
	if ((divq < 1) || (divq > 5))
		return 0xee100000;

	Fvco = Fout << divq; /* 300*16=4800 */
	divr = 0;
#ifdef ATLAS7_DDR_800MHZ
	divf = 60;
#else
	divf = 45; /* (Fvco  / (26) / 2 - 1) */
#endif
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
	unsigned int zdata;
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
	int tXS_cycles;
	int tRC_cycles;
	int tWLO_cycles;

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
	tXS_cycles = max(cycles(tXS, ddr_freq_x16), tXSn);
	tXPDLL_cycles = max(cycles(tXPDLL, ddr_freq_x16), tXPDLLn);
	tZQCS_cycles = max(cycles(tZQCS, ddr_freq_x16), tZQCSn);
	tZQCL_cycles = max(cycles(tZQCL, ddr_freq_x16), tZQCLn);
	tCKSRE_cycles = max(cycles(tCKSRE, ddr_freq_x16), tCKSREn);
	tCKSRX_cycles = max(cycles(tCKSRX, ddr_freq_x16), tCKSRXn);
	tCKE_cycles = max(cycles(tCKE, ddr_freq_x16), tCKEn);
	tMOD_cycles = max(cycles(tMOD, ddr_freq_x16), tMODn);
	tWLO_cycles = cycles(tWLO, ddr_freq_x16);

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

	writel(mode_register_0, ATLAS7_MEMC_PHY_MR0);
	writel(mode_register_1, ATLAS7_MEMC_PHY_MR1);
	writel(mode_register_2, ATLAS7_MEMC_PHY_MR2);
	writel(mode_register_3, ATLAS7_MEMC_PHY_MR3);
	writel((tRC_cycles << 26) | (tRRD_cycles << 22) |
		  (tRAS_cycles << 16) | (tRCD_cycles << 12) |
		  (tRP_cycles << 8) | (tWTR_cycles << 4) |
		 (tRTP_cycles << 0), ATLAS7_MEMC_PHY_DTPR0);
	writel(0x71234000, ATLAS7_MEMC_PHY_DTAR0);
	writel(0x71234008, ATLAS7_MEMC_PHY_DTAR1);
	writel(0x71234010, ATLAS7_MEMC_PHY_DTAR2);
	writel(0x71234018, ATLAS7_MEMC_PHY_DTAR3);
	modify_reg(ATLAS7_MEMC_PHY_DTCR, 0xf0ffffff, 0x0100004f);

	WAIT_PGSR0_IDONE(0xee100000);
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x40001);
	WAIT_PGSR0_IDONE(0xee110000);

	writel(cycles(1000000 >> 1, ddr_freq_x16), ATLAS7_MEMC_TOGCNT1U);
	writel(cycles(100000 >> 1, ddr_freq_x16), ATLAS7_MEMC_TOGCNT100N);
	writel(200, ATLAS7_MEMC_TINIT);
	writel(500, ATLAS7_MEMC_TRSTH);

	val =  0x00000021 | (DDR_2T_EN << 3);
	val |= tfaw_cfg << 18;
	writel(val, ATLAS7_MEMC_MCFG);
	modify_reg(ATLAS7_MEMC_MCFG1, 0xffffffff, (tfaw_cfg_offset << 8));

	writel(3, ATLAS7_MEMC_DFITCTRLDELAY);
	writel(1, ATLAS7_MEMC_DFITPHYWRDATA);
	writel((write_latency & 1) ? ((write_latency - 3) >> 1)
		  : ((write_latency - 4) >> 1), ATLAS7_MEMC_DFITPHYWRLAT);
	writel((read_latency & 1) ? ((read_latency - 3) >> 1) :
		 ((read_latency - 4) >> 1), ATLAS7_MEMC_DFITRDDATAEN);
	writel(15, ATLAS7_MEMC_DFITPHYRDLAT);
	writel(2, ATLAS7_MEMC_DFITDRAMCLKDIS);
	writel(2, ATLAS7_MEMC_DFITDRAMCLKEN);
	writel((unsigned int)((ddr_freq_x16 + 4 * apb_freq - 1) /
				 (4 * apb_freq)), ATLAS7_MEMC_DFITPHYUPDTYPE0);
	writel((unsigned int)((25 * ddr_freq_x16 + apb_freq - 1) /
				 (apb_freq)), ATLAS7_MEMC_DFITPHYUPDTYPE1);
	writel(1, ATLAS7_MEMC_DFISTCFG1);
	val = (3 << 28) | (1 << 24) | (7 << 16);
	val |= (3 << 12) | (1 << 8) | (3<<4) | (1 << 0);
	writel(val, ATLAS7_MEMC_DFILPCFG0);
	writel(0x1, ATLAS7_MEMC_POWCTL);
	poll_reg(ATLAS7_MEMC_POWSTAT, 1, 1, 100000, -1);
	writel(0x8, ATLAS7_MEMC_DFIODTCFG);
	writel((int)(tREFI / 100) | (1 << 31), ATLAS7_MEMC_TREFI);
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

	val = cycles(8 * tREFI * 1000, ddr_freq_x16) - 800;
	modify_reg(ATLAS7_MEMC_PHY_PGCR2, 0xfffc0000, val);
	modify_reg(ATLAS7_MEMC_SCFG, 0xffffffff, 0x1);
	writel(((tWLO_cycles + 5) << 26) | ((tWLMRDn) << 20) |
		  ((tRFC_cycles) << 11) | ((tFAW_cycles) << 5) |
		((tMOD_cycles - 12) << 2) | ((tMRDn - 4) << 0),
		ATLAS7_MEMC_PHY_DTPR1);

	writel(((tCCDn - 4) << 31) | ((tRTWn) << 30) |
		((0) << 29) | ((tDLLKn) << 19) | ((tCKE_cycles + 1) << 15) |
		((max(tXPDLL_cycles, tXP_cycles)) << 10) |
		((max(tXS_cycles, tXSDLLn)) << 0), ATLAS7_MEMC_PHY_DTPR2);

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

		modify_reg(ATLAS7_MEMC_PHY_PIR, ~(1 << 27), (1 << 27));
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
	if (!ddr_retention) {
		/* update zprog and do zq calibration */
		val = (ddr_freq_x16 > 710 * 16) ? 0x5d : 0x1b;
		modify_reg(ATLAS7_MEMC_PHY_ZQ0CR1, 0xffffff00, val);
		modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x0003);
		/* Impedance calibration */
		WAIT_PGSR0_IDONE(0xee1e0000);
	}
	writel((0x0) | (0x0 << 6) | (0x0 << 12) |
		(0x0 << 18) | (0x0 << 24), ATLAS7_MEMC_PHY_DX0BDLR0);
	writel((0x0) | (0x0 << 6) | (0x0 << 12) |
		(0x0 << 18) | (0xa << 24), ATLAS7_MEMC_PHY_DX0BDLR1);
	writel((0x0) | (0x0 << 6) | (0x0 << 12), ATLAS7_MEMC_PHY_DX0BDLR2);
	writel((0x0) | (0x0 << 6) | (0x0 << 12) |
		(0x0 << 18) | (0x0 << 24), ATLAS7_MEMC_PHY_DX1BDLR0);
	writel((0x0) | (0x0 << 6) | (0x0 << 12) |
		(0x0 << 18) | (0xa << 24), ATLAS7_MEMC_PHY_DX1BDLR1);
	writel((0x0) | (0x0 << 6) | (0x0 << 12), ATLAS7_MEMC_PHY_DX1BDLR2);

	modify_reg(ATLAS7_MEMC_PHY_DX0GCR, 0xC7ffffff, 0);
	modify_reg(ATLAS7_MEMC_PHY_DX1GCR, 0xC7ffffff, 0);
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x0201);
	WAIT_PGSR0_IDONE(0xee140000);
	/* read_dqs_gate_training */
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x0401);
	WAIT_PGSR0_IDONE(0xee150000);
	/* write_leveling2 */
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x0801);
	WAIT_PGSR0_IDONE(0xee160000);
	/* read_data_bit_deskew */
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x1001);
	WAIT_PGSR0_IDONE(0xee170000);
	/* write_data_bit_deskew */
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x2001);
	WAIT_PGSR0_IDONE(0xee180000);
	/* read_data_eye_training */
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x4001);
	WAIT_PGSR0_IDONE(0xee190000);
	/* write_data_eye_training */
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x8001);
	WAIT_PGSR0_IDONE(0xee1a0000);
	/* DTMPR=0 (Read Data Training not to use MPR) */
	modify_reg(ATLAS7_MEMC_PHY_DTCR, ~0x40, 0x0);
	modify_reg(ATLAS7_MEMC_PHY_PIR, 0xffffffff, 0x0401);
	/* read_dqs_gate_training */
	WAIT_PGSR0_IDONE(0xee1b0000);

	/* keep zdata in always-on domain memory */
	zdata = readl(ATLAS7_MEMC_PHY_ZQ0SR0) & 0x0fffffff;
	writel(zdata, PWRC_SCRATCH_PAD8);

	return 0;
}

struct PLLREG {
	u32 r_freq;
	u32 r_ssc;
	u32 r_ctrl0;
	u32 r_ctrl1;
	u32 r_st;

};

struct PLLVAL {
	u32 reg_base;
	u32 divf;
	u32 divr;
	u32 sse;
	u32 ssdiv;
	u32 ssmod;
	u32 ssdepth;
	u32 divq1;
	u32 divq2;
	u32 divq3;
	u32 en;
};

#define PLL_AB_CTRL0_SSE			(1 << 12)
#define PLL_AB_CTRL1_DIVQ1_MASK		0x7
#define PLL_AB_CTRL0_RSB			(1 << 0)
#define PLL_AB_CTRL0_BYPASS			(1 << 4)

#define SYS0_SFT 0
#define SYS1_SFT 8
#define SYS2_SFT 16
#define SYS3_SFT 24

#define S2_20_SFT 0
#define S1_20_SFT 8
#define S1_19_SFT 16
#define S1_18_SFT 24
#define S0_20_SFT 0
#define S1_17_SFT 8

#define SYS0_EN BIT(0)
#define SYS1_EN BIT(4)
#define SYS2_EN BIT(8)
#define SYS3_EN BIT(12)

#define SEL_XIN     0
#define SEL_XINiW   1
#define SEL_SYS0    2
#define SEL_SYS1    3
#define SEL_SYS2    4
#define SEL_SYS3    5

#define SEL_SYS2_D20    2   /* PRE-SEL 2 */
#define SEL_SYS1_D20    3   /* PRE-SEL 3 */
#define SEL_SYS1_D19    4   /* PRE-SEL 4 */
#define SEL_SYS1_D18    5   /* PRE-SEL 5 */
#define SEL_SYS0_D20    6   /* PRE-SEL 6 */
#define SEL_SYS1_D17    7   /* PRE-SEL 7 */


const  struct PLLVAL g_pll_tbl[] = {
/* base,divf,divr,sse,ssdiv,ssmod,ssdepth,divq1,divq2,divq3,en */
{CLKC_CPUPLL_AB_FREQ, 60, 0, 0, 0, 0, 0, 2, 0, 0, 0x1},
{CLKC_SYS0_BTPLL_AB_FREQ, 39, 0, 0, 0, 0, 0, 0, 0, 0, 0x3},
{CLKC_SYS1_USBPLL_AB_FREQ, 45, 0, 1, 709, 249, 0, 0, 0, 0, 0x3},
{CLKC_SYS2_ETHPLL_AB_FREQ, 124, 1, 0, 0, 0, 0, 0, 0, 0, 0x0},
{CLKC_SYS3_SSCPLL_AB_FREQ, 255, 0, 1, 710, 128, 1, 0, 0, 0, 0x3},
{0},
};

void pll_init(void)
{
	int offset;
	int tmp;
	int i;
	struct PLLREG *reg;
	u32 val;
	struct PLLVAL *p_plltbl;

	__asm__ __volatile__("@ get_off\n"
			     "adr %0, pll_init\n"
			     "ldr %1, =pll_init\n"
			     "sub %0, %0, %1\n" : "=&r"(offset), "=&r"(tmp)
			     : : );

	p_plltbl = (struct PLLVAL *)((int)g_pll_tbl + offset);

	for (i = 0; i < 6; i++) {
		if (p_plltbl[i].reg_base == 0)
			break;
		reg = (struct PLLREG *)p_plltbl[i].reg_base;
		/* set freq reg */
		writel((p_plltbl[i].divf & 0x1ff) |
		       ((p_plltbl[i].divr & 0x7) << 16), &reg->r_freq);
		/* set SS mode */
		if (p_plltbl[i].sse != 0)
			writel(p_plltbl[i].ssdepth << 20 |
		  p_plltbl[i].ssdiv << 8 | p_plltbl[i].ssmod, &reg->r_ssc);
		modify_reg(&reg->r_ctrl0,
			   ~(PLL_AB_CTRL0_SSE), p_plltbl[i].sse << 12);
		/* set DIVQ for pll out 1/2/3 */
		if (p_plltbl[i].divq1 != 0)
			modify_reg(&reg->r_ctrl1, ~(0x7 << 0),
				   p_plltbl[i].divq1 << 0);
		if (p_plltbl[i].divq2 != 0)
			modify_reg(&reg->r_ctrl1, ~(0x7 << 4),
				   p_plltbl[i].divq2 << 4);
		if (p_plltbl[i].divq3 != 0)
			modify_reg(&reg->r_ctrl1, ~(0x7 << 8),
				   p_plltbl[i].divq3 << 8);
		/* set pll outx en */
		modify_reg(&reg->r_ctrl1, ~(0x7 << 12), p_plltbl[i].en << 12);

		/* clear by-pass bit */
		modify_reg(&reg->r_ctrl0, ~(PLL_AB_CTRL0_BYPASS), 0);

		/* release reset */
		modify_reg(&reg->r_ctrl0, ~(0), PLL_AB_CTRL0_RSB);

		/* wait pll to get locked */
		poll_reg(&reg->r_st, 0x1, 0x1, 100000, -1);
	}
}


static void clk_src_init(void)
{
	/* cpu clock sel */
	writel(4, CLKC_CPU_CLK_SEL);

	/* usb phy clock sel */
	writel(49 << SYS1_SFT, CLKC_USBPHY_CLK_CFG);
	writel(SYS1_EN, CLKC_USBPHY_CLK_DIVENA);
	writel(SEL_SYS1, CLKC_USBPHY_CLK_SEL);
	__udelay(1);
	writel((1<<1) | (1<<28), CLKC_ROOT_CLK_EN1_SET);
	writel((0xf << 11), CLKC_LEAF_CLK_EN4_SET);

	/* bt clock sel */
	writel(12 << SYS0_SFT, CLKC_BTSS_CLK_CFG);
	writel(SYS0_EN, CLKC_BTSS_CLK_DIVENA);
	writel(SEL_SYS0, CLKC_BTSS_CLK_SEL);
	__udelay(1);

	/* rgmii clock sel */
	writel(12 << SYS2_SFT, CLKC_RGMII_CLK_CFG);
	writel(SYS2_EN, CLKC_RGMII_CLK_DIVENA);
	writel(SEL_SYS2, CLKC_RGMII_CLK_SEL);
	__udelay(1);

	/* rgmii clock sel */
	writel(12 << SYS2_SFT, CLKC_RGMII_CLK_CFG);
	writel(SYS2_EN, CLKC_RGMII_CLK_DIVENA);
	writel(SEL_SYS2, CLKC_RGMII_CLK_SEL);
	__udelay(1);


	/* CAN clock sel */
	writel(24 << SYS1_SFT, CLKC_CAN_CLK_CFG);
	writel(SYS1_EN, CLKC_CAN_CLK_DIVENA);
	writel(SEL_SYS1, CLKC_CAN_CLK_SEL);
	__udelay(1);

	/* deint clock sel */
	writel(8 << SYS2_SFT, CLKC_DEINT_CLK_CFG);
	writel(SYS2_EN, CLKC_DEINT_CLK_DIVENA);
	writel(SEL_SYS2, CLKC_DEINT_CLK_SEL);
	__udelay(1);

	/* NAND clock sel */
	writel(1 << SYS1_SFT, CLKC_NAND_CLK_CFG);
	writel(SYS1_EN, CLKC_NAND_CLK_DIVENA);
	writel(SEL_SYS1, CLKC_NAND_CLK_SEL);
	__udelay(1);

	/* DISP0 clock sel */
	writel(3 << SYS1_SFT, CLKC_DISP0_CLK_CFG);
	writel(SYS1_EN, CLKC_DISP0_CLK_DIVENA);
	writel(SEL_SYS1, CLKC_DISP0_CLK_SEL);
	__udelay(1);

	/* DISP1 clock sel */
	writel(3 << SYS1_SFT, CLKC_DISP1_CLK_CFG);
	writel(SYS1_EN, CLKC_DISP1_CLK_DIVENA);
	writel(SEL_SYS1, CLKC_DISP1_CLK_SEL);
	__udelay(1);

	/* GPU clock sel */
	writel(3 << SYS1_SFT, CLKC_GPU_CLK_CFG);
	writel(SYS1_EN, CLKC_GPU_CLK_DIVENA);
	writel(SEL_SYS1, CLKC_GPU_CLK_SEL);
	__udelay(1);

    /* GNSS clock sel: sys0 qa15 */
	writel(8 << SYS1_SFT, CLKC_GNSS_CLK_CFG);
	writel(SYS1_EN, CLKC_GNSS_CLK_DIVENA);
	poll_reg(CLKC_GNSS_CLK_SEL_STATUS, 1, 1, 10000, -1);
	writel(SEL_SYS1, CLKC_GNSS_CLK_SEL);
	poll_reg(CLKC_GNSS_CLK_SEL_STATUS, 1, 1, 10000, -1);
	writel(0x400, CLKC_LEAF_CLK_EN3_SET);
	__udelay(1);

	writel(0x400, CLKC_RSTC_UNIT_SW_RST3_SET);
	__udelay(1);
	writel(0x400, CLKC_LEAF_CLK_EN3_CLR);
	__udelay(1);
	writel(0x400, CLKC_RSTC_UNIT_SW_RST3_CLR);
	__udelay(1);
	writel(0x400,  CLKC_LEAF_CLK_EN3_SET);

	/* Pre-sel clock source */
	writel((15 << S2_20_SFT) | (7 << S1_20_SFT) | (5 << S1_19_SFT) |
		(4 << S1_18_SFT), CLKC_SHARED_DIVIDERS_CFG0);
	writel((3 << S0_20_SFT) | (3 << S1_17_SFT), CLKC_SHARED_DIVIDERS_CFG1);
	writel((1 << 0) | (1 << 4) | (1 << 8) | (1 << 12) |
		(1 << 16) | (1 << 20), CLKC_SHARED_DIVIDERS_ENA);

	writel(4, CLKC_VDEC_CLK_SEL);
	writel(4, CLKC_KAS_CLK_SEL);
	writel(4, CLKC_SDR_CLK_SEL);
	writel(4, CLKC_NOCR_CLK_SEL);
	writel(4, CLKC_NOCD_CLK_SEL);
	writel(5, CLKC_TPIU_CLK_SEL);
	writel(6, CLKC_SEC_CLK_SEL);
	writel(6, CLKC_JPENC_CLK_SEL);
	writel(7, CLKC_SYS_CLK_SEL);
	writel(7, CLKC_G2D_CLK_SEL);
	writel(7, CLKC_GMAC_CLK_SEL);
	writel(7, CLKC_USB_CLK_SEL);
	writel(7, CLKC_VIP_CLK_SEL);
}

/* clk_src_late_init() will be called in 2nd stage */
void clk_src_late_init(void)
{
	/* ioclk */
	writel(3, CLKC_IO_CLK_SEL);
	/* sdphy01 clock sel */
	writel(19 << SYS0_SFT, CLKC_SDPHY01_CLK_CFG);
	writel(SYS0_EN, CLKC_SDPHY01_CLK_DIVENA);
	writel(SEL_SYS0, CLKC_SDPHY01_CLK_SEL);

	/* sdphy23 clock sel */
	writel(19 << SYS0_SFT, CLKC_SDPHY23_CLK_CFG);
	writel(SYS0_EN, CLKC_SDPHY23_CLK_DIVENA);
	writel(SEL_SYS0, CLKC_SDPHY23_CLK_SEL);

	/* sdphy45 clock sel */
	writel(9 << SYS0_SFT, CLKC_SDPHY45_CLK_CFG);
	writel(SYS0_EN, CLKC_SDPHY45_CLK_DIVENA);
	writel(SEL_SYS0, CLKC_SDPHY45_CLK_SEL);

	/* sdphy67 clock sel */
	writel(9 << SYS0_SFT, CLKC_SDPHY67_CLK_CFG);
	writel(SYS0_EN, CLKC_SDPHY67_CLK_DIVENA);
	writel(SEL_SYS0, CLKC_SDPHY67_CLK_SEL);
}


static void s_clock_init(void)
{
	pll_init();
	clk_src_init();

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
	ddr_init(ddr_freq_set_26(), 200);
}
