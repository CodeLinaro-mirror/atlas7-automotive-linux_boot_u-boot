/*
 * Nand flash controller driver for CSR SiRFatlasVI
 *
 * Copyright (c) 2012 Cambridge Silicon Radio Limited, a CSR plc group company.
 *
 * Licensed under GPLv2 or later.
 */

#include <config.h>

#ifdef CONFIG_SIRF_NANDDISK

	.section .rodata,"a"
	.align	2
	.globl	nanddisk_bin_start
nanddisk_bin_start:
/*
 * where to save the NANDDisk.bin is determined later
 */
	.incbin	"drivers/block/nanddisk/NANDDisk.bin"
	.align	2
	.globl	nanddisk_bin_end
nanddisk_bin_end:

	.section .text,"ax"
#endif /* CONFIG_SIRF_NANDDISK */
