/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 * Wang Rong<Rong.Wang@csr.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */
#include <common.h>
#include <asm/io.h>
#include <asm/arch/timer.h>

DECLARE_GLOBAL_DATA_PTR;

#define SIRF_REGV_TO_MS(clk_regv)	((clk_regv) / 1000)
#define SIRF_USEC_TO_REGV(usec)		(usec)

int timer_init(void)
{
	gd->lastinc = 0;
	gd->tbl = 0;

	return 0;
}

/*
 * timer without interrupts
 */
unsigned long get_timer(unsigned long base)
{
	return get_timer_masked() - base;
}

/* delay x useconds */
void __udelay(unsigned long usec)
{
	unsigned long tmo = SIRF_USEC_TO_REGV(usec);
	unsigned long now, last;

	writel(0x1, TIMER_LATCH);
	last = readl(TIMER_LATCHED_LO);

	while (tmo > 0) {
		writel(0x1, TIMER_LATCH);
		now = readl(TIMER_LATCHED_LO);
		tmo -= now - last;
		last = now;
	}
}

unsigned long get_timer_masked(void)
{
	unsigned long now;

	writel(0x1, TIMER_LATCH);
	now = readl(TIMER_LATCHED_LO);

	now = SIRF_REGV_TO_MS(now);
	gd->tbl += now - gd->lastinc;
	gd->lastinc = now;

	return gd->tbl;
}

/*
 * This function is derived from PowerPC code (read timebase as long long).
 * On ARM it just returns the timer value.
 */
unsigned long long get_ticks(void)
{
	return get_timer(0);
}

/*
 * This function is derived from PowerPC code (timebase clock frequency).
 * On ARM it returns the number of timer ticks per second.
 */
unsigned long get_tbclk(void)
{
	return CONFIG_SYS_HZ;
}
