#include <config.h>
#include <linux/linkage.h>
#include <asm/armv7.h>
#include <asm/gic.h>
#include <asm/arch/uart.h>

#define GIC_DIST_BASE (CONFIG_ARM_GIC_BASE_ADDRESS + GIC_DIST_OFFSET)
#define GIC_CPU_BASE (CONFIG_ARM_GIC_BASE_ADDRESS + GIC_CPU_OFFSET_A15)

.arch_extension sec

#ifdef CONFIG_CSRVISOR_SUPPORT

/* the vector table for secure state */
_sirf_monitor_vectors:
	.word 0	/* reset */
	.word 0 /* undef */
	adr pc, _sirf_secure_monitor
	.word 0
	.word 0
	.word 0
	.word 0
	.word 0

	.align	5
_sirf_secure_monitor:
#define SCR_BIT_0_NS                  0b0000001
#define SCR_BIT_5_AW_MODIFY_ENABLE    0b0100000
#define SCR_NS  SCR_BIT_0_NS | SCR_BIT_5_AW_MODIFY_ENABLE
	mov	r0, #SCR_NS
	mcr     p15, 0, r0, c1, c1, 0
	movs	pc, lr

ENTRY(sirf_smp_pen)
	/* disable FIQ and IRQ, set CPU1 to SVC32, set VBAR */
	mrs     r0, cpsr
	and     r1, r0, #0x1f
	bic     r0, r0, #0x1f
	orr     r0, r0, #0x13           @ set SVC mode
	orr     r0, r0, #0xc0           @ disable FIQ and IRQ
	msr     cpsr,r0
	ldr     r1, =_start
	mcr     p15, 0, r1, c12, c0, 0  @ set VBAR

	/* clear wake up MAGIC */
	mov	r0, #0x0
	ldr	r1, =SMP_WAKEMAGIC_ADDR
	str	r0, [r1]

	/* print AB */
	ldr	r1,=UART1_TXFIFO_DATA
	mov	r0,#0x41
	str	r0,[r1]
	mov	r0,#0x42
	str	r0,[r1]

	/* Set NSACR: all copros to non-sec */
	movw    r1, #0x3fff
	movt    r1, #0x0006
	mcr     p15, 0, r1, c1, c1, 2

	/* set SGI to non-security */
#define GIC_DIST_IGROUP         (GIC_DIST_BASE + 0x080)
	ldr  r0, =0xffffffff
	ldr  r1, =GIC_DIST_IGROUP
	str  r0, [r1]

	/* init GIC CPU interfaces */
#define GIC_CPU_CTRL           (GIC_CPU_BASE + 0x00)
#define GIC_CPU_PRIMASK        (GIC_CPU_BASE + 0x04)
	ldr  r0, =0xf0
	ldr  r1, =GIC_CPU_PRIMASK
	str  r0, [r1]

	ldr  r0, =0x1fb
	ldr  r1, =GIC_CPU_CTRL
	str  r0, [r1]

	/* set MVBAR */
	adr     r1, _sirf_monitor_vectors
	mcr     p15, 0, r1, c12, c0, 1

	/* switch to non-secure mode */
	isb
	smc #0

	/* set non-secure VBAR */
	ldr     r1, =_start
	mcr     p15, 0, r1, c12, c0, 0

	/* sleep again and wait for frontend OS to wakeup */
	b       smp_waitloop
ENDPROC(sirf_smp_pen)

ENTRY(smp_waitloop)
	wfe
	/* check magic*/
	ldr     r0, =SMP_WAKEMAGIC_ADDR
	ldr     r0, [r0]

	ldr     r1, =SMP_WAKEMAGIC_VALUE
	cmp     r0, r1
	bne     smp_waitloop

	adr     r0, sirf_smp_pen
	ldr     r1, =SMP_PEN_ADDR
	ldr     r1, [r1]
	cmp     r0, r1
	beq     smp_waitloop
	mov     pc, r1
ENDPROC(smp_waitloop)
#endif
