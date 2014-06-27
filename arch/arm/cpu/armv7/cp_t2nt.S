/*
 * hyper_asm: module to enable booting 2 OS
 *
 * Copyright (C) 2012 Cambridge Silicon Radio Limited
 * Copyright (C) 2012 Peiyi Li <Peiyu.Li@csr.com>
 * Copyright (C) 2012 Barry Song <Baohua.Song@csr.com>
 *
 * This program is free software// you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation// either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY// without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program// if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <asm/ptrace.h>
#include <linux/linkage.h>

#define NS_BIT 0x1

.macro cmode  mode, tmpreg
mrs     \tmpreg, cpsr
bic     \tmpreg,\tmpreg,#0x1f
orr     \tmpreg,\tmpreg,\mode
msr     cpsr_cxsf, \tmpreg
.endm

//space to save the world context
	.align  4
ContextBuf:
	.space 0x400

ENTRY(restore_context)
	ldr     r0, =ContextBuf

	cmode    #SYSTEM_MODE, r1
	ldmia    r0!, {r4-r12,sp,lr}

	cmode    #SVC_MODE, r1
	ldmia    r0!, {r1,sp,lr}
	msr      spsr_cxsf, r1

	cmode    #ABT_MODE, r1
	ldmia    r0!, {r1,sp,lr}
	msr      spsr_cxsf, r1

	cmode    #UND_MODE, r1
	ldmia    r0!, {r1,sp,lr}
	msr      spsr_cxsf, r1

	cmode    #IRQ_MODE, r1
	ldmia    r0!, {r1,sp,lr}
	msr      spsr_cxsf, r1

	cmode    #FIQ_MODE, r1
	ldmia    r0!, {r1,r8-r12,sp,lr}

	ldmia    r0!, {r2,r3}
	mcr      p15, 0, r3, c13, c0, 2
	orr      r2, r2, #I_BIT
	msr      cpsr_cxsf, r2
	mov      r0, #1
	bx       lr
ENDPROC(restore_context)

ENTRY(save_context)
	ldr     r0, =ContextBuf
	mrs     r2, cpsr

	cmode   #SYSTEM_MODE, r1
	stmia   r0!, {r4-r12,sp,lr}    //save r0-r12,sp,lr (r0-r3 are corrupted)

	cmode   #SVC_MODE, r1
	mrs     r1, spsr
	stmia   r0!, {r1,sp,lr}        //spsr,sp,lr

	cmode   #ABT_MODE, r1
	mrs     r1, spsr
	stmia   r0!, {r1,sp,lr}        //spsr,sp,lr

	cmode   #UND_MODE, r1
	mrs     r1, spsr
	stmia   r0!, {r1,sp,lr}        //spsr,sp,lr

	cmode   #IRQ_MODE, r1
	mrs     r1, spsr
	stmia   r0!, {r1,sp,lr}        //spsr,sp,lr

	cmode   #FIQ_MODE, r1
	mrs     r1, spsr
	stmia   r0!, {r1,r8-r12,sp,lr}   //spar, r8-r12,sp,lr

	msr     cpsr, r2
	mrc     p15, 0, r3, c13, c0, 2
	stmia   r0!, {r2, r3}            //cpsr, TPIDRURW

	stmfd   sp!, {r4-r12}
	cmode   #MONITOR_MODE, r1

	MRC p15, 0,r0, c1, c0, 0 // Read SCTLR
	MRC p15, 0, r1, c2, c0, 0 // Read 32-bit TTBR0
	MRC p15, 0, r2, c2, c0, 1 // Read 32-bit TTBR1
	MRC p15, 0, r3, c2, c0, 2 // Read 32-bit TTBR1
	MRC p15, 0, r4, c3, c0, 0 // Read DACR
	MRC p15, 0, r5, c12, c0, 0 // Read VBAR
	mrc p15, 0, r6, c1, c0, 1 //auxiliary Control register
	mrc p15, 0, r7, c1, c0, 2 //coprocessor access control register
	mrc p15, 0, r8, c10, c2, 0     // Read PRRR register
	mrc p15, 0, r9, c10, c2, 1     // Read NMRR register

	ldr     r0, =restore_context
	mcr     p15, 0, r0, c13, c0, 2   //save restore_context addr to TPIDRURW
#if 0
	mov  r10, #1                //NS=1
	MCR p15, 0, r10, c1, c1, 0

	MCR p15, 0,r0, c1, c0, 0 // Write SCTLR
	MCR p15, 0, r1, c2, c0, 0 // Write 32-bit TTBR0
	MCR p15, 0, r2, c2, c0, 1 // Write 32-bit TTBR1
	MCR p15, 0, r3, c2, c0, 2 // Write 32-bit TTBR1
	MCR p15, 0, r4, c3, c0, 0 // Write DACR
	MCR p15, 0, r5, c12, c0, 0 // Write VBAR
	MCR p15, 0, r6, c1, c0, 1 //auxiliary Control register
	MCR p15, 0, r7, c1, c0, 2 //coprocessor access control register
	MCR p15, 0, r8, c10, c2, 0     // Write PRRR register
	MCR p15, 0, r9, c10, c2, 1     // Write NMRR register

	ldr     r0, =restore_context
	mcr     p15, 0, r0, c13, c0, 2   //save restore_context addr to TPIDRURW

	//hypervisor will get this address go back uboot

	mov  r10, #0                //NS=0
	MCR p15, 0, r10, c1, c1, 0
#endif
	cmode   #SVC_MODE, r1

	ldmfd   sp!, {r4-r12}

	mov     r0, #0
	bx      lr
ENDPROC(save_context)
