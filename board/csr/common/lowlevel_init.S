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
#include <linux/linkage.h>
#include <asm/system.h>
#include <asm-offsets.h>
#include <asm/arch/cpu.h>
#include <asm/arch/uart.h>
#include <asm/arch/clkc.h>
#include <asm/arch/ipc.h>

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

### dependent mode:
### m3load -> wakeup_m3 -> load_stage2 -> launch_stage2 -> start.s
### independent mode:
### load_stage2 -> launch_stage2 -> start.s
###

	/* check whether already in DDR  */
	ldr     r1, =CONFIG_SYS_SDRAM_BASE
	adr     r2, lowlevel_init
	cmp     r1, r2
	blt     _exit

	bl      clock_init
	bl      ddr_init

	/* check boot mode  */
	ldr     r0, =CPU_BOOT_CFG
	ldr     r1, [r0]
	ands    r1, r1, #M3_BOOT_TYPE_INDEP
	bne	independent_mode /* branch to independent process */

	/* enter dependent mode, load firmware for M3 if needed*/
	#check dependent mode wakeup in sram
	ldr     r0, =CLKC_RSTC_STATUS
	ldr     r1, [r0]
	ldr     r2, =0x08001000
	ands    r1, r1, r2
	beq     m3load

	ldr     r0, =PWRC_SCRATCH_PAD2_F
	ldr     r1, [r0]
	ldr     r2, =M3_SRAM_BASE
	cmp     r1, r2
	blt     m3load

	#check ddr retention flag, zero: DDR not retained, should reload m3
	ldr     r0, =PWRC_SCRATCH_PAD10_F
	ldr     r1, [r0]
	cmp     r1, #0x0
	beq     m3load

	#a7 tells m3 to go ahead because DDR is accessible now
	b       wakeup_m3
	b       load_stage2
_exit:
	mov     pc, lr
	### main procedure end ###
	b       .   /* never be here */


	/** load 2nd stage u-boot **/
ENTRY(load_stage2)
	/* ROM_LOAD_IDX */
	ldr     r0, =ROM_LOAD_INDEX
	ldr     r1, =0x1
	str     r1,[r0]
	/* ROM_LAUNCH_ADDR */
	ldr     r0, =P_BOOTLOADER_LAUNCH_ADRS
	ldr     r1, =launch_stage2
	str     r1, [r0]
	/* ROM_RETURN_ADRS */
	ldr     r0, =ROM_RETURN_ADRS
	ldr     r1, [r0]
	bx      r1
	b	.
	.ltorg
ENDPROC(load_stage2)

	/** lauch uboot stage2 **/
ENTRY(launch_stage2)
	mov     r4,#0x10
pr:
	#print 'E'
	mov     r0,#0x45
	bl      printch
	subs    r4, r4, #1
	bne     pr
	bl		clk_src_late_init
	#tell M3, A7 ready
#define M3_SYNC_FLAG	0x44cc77dd
	ldr		r4, =CLKC_CLKC_SW_REG5
	ldr		r5, =M3_SYNC_FLAG
	str		r5, [r4]
	b       _start  /* return to start.s */
	.ltorg
ENDPROC(launch_stage2)

	/** m3load: A7 ROM code load firmware for m3 **/
ENTRY(m3load)
	#load image for m3
	/* ROM_LOAD_IDX */
	ldr     r0, =ROM_LOAD_INDEX
	ldr     r1, =0x2
	str     r1,[r0]
	/* ROM_LAUNCH_ADDR */
	ldr     r0, =P_BOOTLOADER_LAUNCH_ADRS
	adr     r1, wakeup_m3
	str     r1, [r0]
	/* ROM_RETURN_ADRS */
	ldr     r0, =ROM_RETURN_ADRS
	ldr     r1, [r0]
	bx      r1
	b	.
	.ltorg
ENDPROC(m3load)

	/** wakeup_m3: A7 wake up m3 by IPC **/
ENTRY(wakeup_m3)
	ldr     r0, =CLKC_ROOT_CLK_EN1_SET
	ldr     r1, =0x1000
	str     r1, [r0] 			/* enable ipc clock */
	ldr     r0, =M3_WAKEUP_FLAG_ADDR
	ldr     r1, =M3_WAKEUP_FLAG_VALID   /* wakeup flag */
	str     r1, [r0]
	ldr     r0, =M3_WAKEUP_JUMP_ADDR
#ifdef A7DA_M3_SRAM
	ldr r1, =M3_SRAM_BASE /* M3 code jump to here */
#else
	ldr r1, =0x0fe00000 /* M3 code jump to here */
#endif
	str     r1, [r0]
	ldr     r0, =IPC_TRGT2_INIT0_1
	ldr     r1, =0xFFFFFFFF
	str     r1, [r0]
	b       load_stage2
ENDPROC(wakeup_m3)

/*m3 romcode got false boot mode on first boot, retry xip boot as workaround*/
ENTRY(xip_wakeup_m3)
	 ldr r0, =CLKC_ROOT_CLK_EN1_SET
	 ldr r1, =0x1000
	 str r1, [r0] /* enable ipc clock */
	 ldr r0, =M3_WAKEUP_FLAG_ADDR
	 ldr r1, =M3_WAKEUP_FLAG_VALID /* wakeup flag */
	 str r1, [r0]
	 ldr r0, =M3_WAKEUP_JUMP_ADDR
	 ldr r1, =M3_ROM_BASE /* M3 code jump to here */
	 str r1, [r0]
	 ldr r0, =IPC_TRGT2_INIT0_1
	 ldr r1, =0xFFFFFFFF
	 str r1, [r0]
	 b load_stage2
ENDPROC(xip_wakeup_m3)

independent_mode:
	b       xip_wakeup_m3
	b       .

	/** printch: print char to uart1 **/
ENTRY(printch)
	stmfd   sp!, {r5-r7, lr}
1:
	ldr     r6, =UART1_TXFIFO_STATUS
	ldr     r7, [r6]
	ldr     r5, =0x20
	ands    r7, r7, r5
	bne     1b
	ldr     r6, =UART1_TXFIFO_DATA
	str     r0,[r6]
	ldmfd   sp!, {r5-r7, pc}
ENDPROC(printch)

#endif

#ifdef DO_CS_PATCH
	@ Memory 1 CS patch
	ldr     r0, =MEMC_PHY_PGCR
	ldr     r1, [r0]
	and     r1, r1, #0xc0000
	cmp     r1, #0x40000
	bne     No_Mem_Patch

	ldr     r5, =0xFFF03007
	ldr     r0, =MEMC_PHY_DX0DQSTR
	ldr     r1, [r0]
	and     r2, r1, r5
	and     r3, r1, #0x7
	mov     r3, r3, LSL #3
	and     r4, r1, #0x3000
	mov     r4, r4, LSL #2
	mov     r1, #0x0
	orr     r1, r2, r3
	orr     r1, r1, r4
	str     r1, [r0]

	ldr     r0, =MEMC_PHY_DX1DQSTR
	ldr     r1, [r0]
	and     r2, r1, r5
	and     r3, r1, #0x7
	mov     r3, r3, LSL #3
	and     r4, r1, #0x3000
	mov     r4, r4, LSL #2
	mov     r1, #0x0
	orr     r1, r2, r3
	orr     r1, r1, r4
	str     r1, [r0]

	ldr     r0, =MEMC_PHY_DX2DQSTR
	ldr     r1, [r0]
	and     r2, r1, r5
	and     r3, r1, #0x7
	mov     r3, r3, LSL #3
	and     r4, r1, #0x3000
	mov     r4, r4, LSL #2
	mov     r1, #0x0
	orr     r1, r2, r3
	orr     r1, r1, r4
	str     r1, [r0]

	ldr     r0, =MEMC_PHY_DX3DQSTR
	ldr     r1, [r0]
	and     r2, r1, r5
	and     r3, r1, #0x7
	mov     r3, r3, LSL #3
	and     r4, r1, #0x3000
	mov     r4, r4, LSL #2
	mov     r1, #0x0
	orr     r1, r2, r3
	orr     r1, r1, r4
	str     r1, [r0]

	@ LPDDR2, not set a14
	ldr     r0, =DENALI_CTL_00
	ldr     r1, [r0]
	and     r1, r1, #0xff00
	cmp     r1, #0x500
	beq     No_Mem_Patch

	@ set a14
	ldr     r0, =MEMC_PHY_00
	ldr     r1, [r0]
	orr     r1, r1, #0x1
	str     r1, [r0]

No_Mem_Patch:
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
	bic	r5,r5, #(0x1 << 12) @ clear FORCE_SHUTDOWN_EN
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

	/*
	 * Bootrom turns MMU on and map 16MB memory
	 * here we disable MMU before resuming back into kernel
	 * otherwise, there are only 16MB memory accessable for
	 * kernel, kernel will get data abort while taking back
	 * v7_do_resume function
	 */
	mrc     p15, 0, r1, c1, c0, 0           @ ctrl register
	bic     r1, r1, #0x1
	mcr     p15, 0, r1, c1, c0, 0           @ disable MMU
	isb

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
