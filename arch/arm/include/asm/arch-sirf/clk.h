/*
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation's version 2 of
 * the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#ifndef __SIRF_CLK_H
#define __SIRF_CLK_H

#ifdef CONFIG_ARCH_MARCO
#define CLK_CTRL_BASE				0xC3000000
#else
#define CLK_CTRL_BASE				0x88000000
#endif
#define CLKC_CLK_EN0				(CLK_CTRL_BASE + 0x0000)
#define CLKC_CLK_EN1				(CLK_CTRL_BASE + 0x0004)

#define CLK_USB1_EN				(1 << 17)

#endif
