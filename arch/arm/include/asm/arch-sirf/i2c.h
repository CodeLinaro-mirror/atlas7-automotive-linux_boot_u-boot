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

#ifndef __SIRF_I2C_H
#define __SIRF_I2C_H

#ifdef CONFIG_ARCH_MARCO
#define PERIPHERAL_BASE				0xCC000000
#else
#define PERIPHERAL_BASE				0xB0000000
#endif
#define I2C0_MODULE_BASE			(PERIPHERAL_BASE + 0x000E0000)
#define I2C1_MODULE_BASE			(PERIPHERAL_BASE + 0x000F0000)

/*
 * Mask definitions for I2C status register
 */
#define I2C_STATUS_BUSY				(0x1 << 0)
#define I2C_STATUS_TRANSFERING			(0x1 << 1)
#define I2C_STATUS_NACK				(0x1 << 2)
#define	I2C_STATUS_CMD_FINISH_INT		(0x1 << 8)
#define	I2C_STATUS_ERROR_INT			(0x1 << 9)
#define	I2C_STATUS_CMD_INDEX_MASK		(0xf << 16)

/*
 * Mask definitions for I2C control register
 */
#define I2C_CTRL_RESET				(0x1 << 0)
#define I2C_CTRL_CORE_EN			(0x1 << 1)
#define I2C_CTRL_MODE_M				(0x1 << 2)
#define I2C_CTRL_CMD_FINISH_INT_EN		(0x1 << 11)
#define	I2C_CTRL_ERROR_INT_EN			(0x1 << 12)

/*
 * Mask definitions for I2C CMD register
 */
#define	I2C_CMD_RP_NUM_MASK			(0x7 << 0)
#define	I2C_CMD_NACK				(0x1 << 3)
#define	I2C_CMD_WRITE				(0x1 << 4)
#define	I2C_CMD_READ				(0x1 << 5)
#define	I2C_CMD_SEND_STOP			(0x1 << 6)
#define	I2C_CMD_SEND_START			(0x1 << 7)

/*
 * Mask definitions for I2C line input filter of SDA delay
 */
#define	I2C_NO_FILTER				(0x0 << 8)
#define	I2C_3_IOCLK_FILTER			(0x1 << 8)
#define	I2C_6_IOCLK_FILTER			(0x2 << 8)
#define	I2C_10_IOCLK_FILTER			(0x3 << 8)

bool i2c_init(int, u32);
bool i2c_read(int port_index, u32 dev_addr,
	u32 reg_addr, u8 *bit_map);
bool i2c_write(int port_index, u32 dev_addr,
	u32 reg_addr, u8 bit_map);
bool i2c_dev_reg_read(int port_index, u32 dev_addr,
	u32 reg_addr, u8 *bit_map);


#endif
