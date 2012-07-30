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
