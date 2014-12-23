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

	ldr     r0, =restore_context
	mcr     p15, 0, r0, c13, c0, 2   //save restore_context addr to TPIDRURW

	cmode   #SVC_MODE, r1
	ldmfd   sp!, {r4-r12}

	mov     r0, #0
	bx      lr
ENDPROC(save_context)
