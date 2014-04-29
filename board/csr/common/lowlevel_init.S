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

#include <config.h>
#include <version.h>
#include <asm/arch/cpu.h>

        .macro WAITCPUIOBRGBESYNCING
1:
                ldr    r3, =CPU_IO_BRIDGE
                ldr    r3, [r3,#0x0]
                tst    r3, #0x1
                bne    1b
        .endm

.globl lowlevel_init
lowlevel_init:

#ifdef CONFIG_ARCH_ATLAS7
	mov	pc, lr
#endif
	ldr	r7, =CPU_IO_BRIDGE
	ldr r6, =PWRC_BASE_PHYS
	WAITCPUIOBRGBESYNCING
	add	r5,r6,#PWRC_PDN_CTRL
	str	r5,[r7,#CPUIOBRG_ADDR]
	mov	r4,#0
	str	r4,[r7,#CPUIOBRG_WRBE]
	mov	r4,#1
	str	r4,[r7,#CPUIOBRG_CTRL]
	WAITCPUIOBRGBESYNCING
	ldr	r9,[r7, #CPUIOBRG_DATA]
	orr	r5,r9, #0x380
	str	r5,[r7, #CPUIOBRG_DATA]
	mov	r4,#0xf1
	str	r4,[r7, #CPUIOBRG_WRBE]
	mov	r4,#1
	str	r4,[r7, #CPUIOBRG_CTRL]
	WAITCPUIOBRGBESYNCING
	tst	r9,#0x6
	beq	ColdBoot

	WAITCPUIOBRGBESYNCING
	add	r5,r6,#PWRC_PON_STATUS
	str	r5,[r7,#CPUIOBRG_ADDR]
	mov	r4,#0
	str	r4,[r7,#CPUIOBRG_WRBE]
	mov	r4,#1
	str	r4,[r7,#CPUIOBRG_CTRL]
	WAITCPUIOBRGBESYNCING
	ldr	r8,[r7,#CPUIOBRG_DATA]
	tst	r8,#PWRC_WARM_BOOT_BIT
	beq	ColdBoot

	bic	r8,r8,#PWRC_WARM_BOOT_BIT
	add	r5,r6,#PWRC_PON_STATUS
	str	r5,[r7,#CPUIOBRG_ADDR]
	str	r8,[r7,#CPUIOBRG_DATA]
	mov	r4,#0xf1
	str	r4,[r7,#CPUIOBRG_WRBE]
	mov	r4,#1
	str	r4,[r7,#CPUIOBRG_CTRL]
	WAITCPUIOBRGBESYNCING

	add	r5,r6,#PWRC_SCRATCH_PAD1
	str	r5,[r7,#CPUIOBRG_ADDR]
	mov	r4,#0
	str	r4,[r7,#CPUIOBRG_WRBE]
	mov	r4,#1
	str	r4,[r7,#CPUIOBRG_CTRL]
	WAITCPUIOBRGBESYNCING
	ldr	r2,[r7,#CPUIOBRG_DATA]

#ifdef CONFIG_ARCH_MARCO
	/*
	 * for marco, bootrom turns MMU on and map 16MB memory
	 * here we disable MMU before resuming back into kernel
	 * otherwise, there are only 16MB memory accessable for
	 * kernel, kernel will get data abort while taking back
	 * v7_do_resume function
	 */
	mrc     p15, 0, r1, c1, c0, 0           @ ctrl register
	bic     r1, r1, #0x1
	mcr     p15, 0, r1, c1, c0, 0           @ disable MMU
	isb
#endif
	/* jump to kernel */
	bx	r2

ColdBoot:

	adr	r0, ResetBoot
	ldr	r1, =P_BOOTLOADER_LAUNCH_ADRS
	str	r0, [r1]

	ldr	r0, =BOOTLOADER_LOAD_ADRS
	ldr	r1, =P_BOOTLOADER_LOAD_ADRS
	str	r0, [r1]

	/* jump back to rom code*/
	ldr	r0, =ROM_RETURN_ADRS
	ldr	r1, [r0]
	bx	r1

ResetBoot:
	bl      cpu_init_cp15
	ldr     sp, =(CONFIG_SYS_INIT_SP_ADDR)
	bic     sp, sp, #7 /* 8-byte alignment for ABI compliance */
	ldr     r0,=0x00000000
	ldr pc, __main__

__main__: .word _main
