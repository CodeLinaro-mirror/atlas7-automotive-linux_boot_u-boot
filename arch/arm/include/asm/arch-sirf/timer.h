/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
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

#ifndef __SIRF_TIMER_H
#define __SIRF_TIMER_H

#ifdef CONFIG_ARCH_MARCO
#define OST_MODULE_BASE				0xCC020000
#define TIMER_32COUNTER_0_CTRL			(OST_MODULE_BASE + 0x0000)
#define TIMER_32COUNTER_1_CTRL			(OST_MODULE_BASE + 0x0004)
#define TIMER_32COUNTER_2_CTRL			(OST_MODULE_BASE + 0x0008)
#define TIMER_32COUNTER_3_CTRL			(OST_MODULE_BASE + 0x000c)
#define TIMER_32COUNTER_4_CTRL			(OST_MODULE_BASE + 0x0010)
#define TIMER_32COUNTER_5_CTRL			(OST_MODULE_BASE + 0x0014)
#define TIMER_MATCH_0				(OST_MODULE_BASE + 0x0018)
#define TIMER_MATCH_1				(OST_MODULE_BASE + 0x001c)
#define TIMER_MATCH_2				(OST_MODULE_BASE + 0x0020)
#define TIMER_MATCH_3				(OST_MODULE_BASE + 0x0024)
#define TIMER_MATCH_4				(OST_MODULE_BASE + 0x0028)
#define TIMER_MATCH_5				(OST_MODULE_BASE + 0x002c)
#define TIMER_32COUNTER_0_MATCH_NUM		(OST_MODULE_BASE + 0x0030)
#define TIMER_32COUNTER_1_MATCH_NUM		(OST_MODULE_BASE + 0x0034)
#define TIMER_32COUNTER_2_MATCH_NUM		(OST_MODULE_BASE + 0x0038)
#define TIMER_32COUNTER_3_MATCH_NUM		(OST_MODULE_BASE + 0x003c)
#define TIMER_32COUNTER_4_MATCH_NUM		(OST_MODULE_BASE + 0x0040)
#define TIMER_32COUNTER_5_MATCH_NUM		(OST_MODULE_BASE + 0x0044)
#define TIMER_COUNTER_0				(OST_MODULE_BASE + 0x0048)
#define TIMER_COUNTER_1				(OST_MODULE_BASE + 0x004c)
#define TIMER_COUNTER_2				(OST_MODULE_BASE + 0x0050)
#define TIMER_COUNTER_3				(OST_MODULE_BASE + 0x0054)
#define TIMER_COUNTER_4				(OST_MODULE_BASE + 0x0058)
#define TIMER_COUNTER_5				(OST_MODULE_BASE + 0x005c)
#define TIMER_INTR_STATUS			(OST_MODULE_BASE + 0x0060)
#define TIMER_WATCHDOG_EN			(OST_MODULE_BASE + 0x0064)
#define TIMER_64COUNTER_CTRL			(OST_MODULE_BASE + 0x0068)
#define TIMER_64COUNTER_LO			(OST_MODULE_BASE + 0x006c)
#define TIMER_64COUNTER_HI			(OST_MODULE_BASE + 0x0070)
#define TIMER_64COUNTER_LOAD_LO			(OST_MODULE_BASE + 0x0074)
#define TIMER_64COUNTER_LOAD_HI			(OST_MODULE_BASE + 0x0078)
#define TIMER_64COUNTER_RLATCHED_LO		(OST_MODULE_BASE + 0x007c)
#define TIMER_64COUNTER_RLATCHED_HI		(OST_MODULE_BASE + 0x0080)
#else
#define OST_MODULE_BASE				0xb0020000
#define TIMER_COUNTER_LO			(OST_MODULE_BASE + 0x0000)
#define TIMER_COUNTER_HI			(OST_MODULE_BASE + 0x0004)
#define TIMER_MATCH_0				(OST_MODULE_BASE + 0x0008)
#define TIMER_MATCH_1				(OST_MODULE_BASE + 0x000c)
#define TIMER_MATCH_2				(OST_MODULE_BASE + 0x0010)
#define TIMER_MATCH_3				(OST_MODULE_BASE + 0x0014)
#define TIMER_MATCH_4				(OST_MODULE_BASE + 0x0018)
#define TIMER_MATCH_5				(OST_MODULE_BASE + 0x001c)
#define TIMER_STATUS				(OST_MODULE_BASE + 0x0020)
#define TIMER_INT_EN				(OST_MODULE_BASE + 0x0024)
#define TIMER_WATCHDOG_EN			(OST_MODULE_BASE + 0x0028)
#define TIMER_DIV				(OST_MODULE_BASE + 0x002c)
#define TIMER_LATCH				(OST_MODULE_BASE + 0x0030)
#define TIMER_LATCHED_LO			(OST_MODULE_BASE + 0x0034)
#define TIMER_LATCHED_HI			(OST_MODULE_BASE + 0x0038)
#endif

#define SIRFSOC_TIMER_WDT_INDEX			5

#endif
