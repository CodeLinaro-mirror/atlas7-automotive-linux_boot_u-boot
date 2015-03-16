/*
 * atlas7_wdt.c
 *
 * (C) Copyright 2015
 * Yanchang.Li@csr.com
 *
 * SPDX-License-Identifier:	GPL-2.0
 *
 * Watchdog driver for the CSR ATLAS7 watchdog
 *
 */

#include <common.h>
#include <watchdog.h>
#include <asm/io.h>
#include <asm/processor.h>
#include <asm/arch/cpu.h>
#include <asm/arch/timer.h>
#include <asm/arch/clkc.h>

/* Hardware timeout in ms */
#define WDT_HW_TIMEOUT 60000

#define A7DA_CPU_CLK_26M	0
#define A7DA_CLK_STABLE BIT(0)

static void atlas7_wdt_init(void)
{
	u32 timer_div;

	timer_div = CONFIG_IO_CLK_FREQ / CONFIG_CLOCK_TICK_RATE - 1;
	writel(0, ATLAS7_WATCHDOG_CTRL);
	writel(0, ATLAS7_WATCHDOG_COUNTER);
	writel(timer_div << 16, ATLAS7_WATCHDOG_CTRL);
}

void hw_watchdog_disable(void)
{
	u32 ctrl;

	ctrl = readl(ATLAS7_WATCHDOG_CTRL);
	ctrl &= ~0x3;
	writel(ctrl, ATLAS7_WATCHDOG_CTRL);
	/* disable watchdog */
	writel(0, TIMER_WATCHDOG_EN);
}

static void atlas7_wdt_set_timeout(unsigned int timeout)
{
	timeout *= CONFIG_CLOCK_TICK_RATE / 1000;
	/* WA for A0 chip: need to switch CPU clk to 26M first. */
	writel(A7DA_CPU_CLK_26M, CLKC_CPU_CLK_SEL);
	while (!(A7DA_CLK_STABLE & readl(CLKC_CPU_CLK_SEL_STATUS)))
		cpu_relax();
	hw_watchdog_disable();
	/* set watchdog counter initial value */
	writel(0, ATLAS7_WATCHDOG_COUNTER);
	/* set watchdog match reg */
	writel(timeout, ATLAS7_WATCHDOG_MATCH);
	/* kick off watchdog timer */
	writel(readl(ATLAS7_WATCHDOG_CTRL) | 0x3, ATLAS7_WATCHDOG_CTRL);
	/* enable watchdog reset function */
	writel(A7DA_WDOG_EN_BIT, TIMER_WATCHDOG_EN);
}

void  hw_watchdog_init(void)
{
	atlas7_wdt_init();
	atlas7_wdt_set_timeout(WDT_HW_TIMEOUT);
}

void hw_watchdog_reset(void)
{
	atlas7_wdt_set_timeout(WDT_HW_TIMEOUT);
}

void  reset_cpu(unsigned long ignored)
{
	atlas7_wdt_init();
	atlas7_wdt_set_timeout(1);
	while (1)
		cpu_relax();
}
