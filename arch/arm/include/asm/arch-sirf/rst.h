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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#ifndef __SIRF_RST_H
#define __SIRF_RST_H

#ifdef CONFIG_ARCH_MARCO
#define RESET_CONTROLLER_BASE			0xC2000000
#define RESET_SR0_SET				(RESET_CONTROLLER_BASE + 0x0000)
#define RESET_SR0_CLR				(RESET_CONTROLLER_BASE + 0x0004)
#define RESET_SR1_SET				(RESET_CONTROLLER_BASE + 0x0008)
#define RESET_SR1_CLR				(RESET_CONTROLLER_BASE + 0x000C)
#else
#define RESET_CONTROLLER_BASE			0x88010000
#define RESET_SR0				(RESET_CONTROLLER_BASE + 0x0000)
#define RESET_SR1				(RESET_CONTROLLER_BASE + 0x0004)
#endif

#define SYS_RST					(1 << 31)
#define USB0_RESET				(1 << 8)
#define USB1_RESET				(1 << 9)

#endif
