/*
 * (C) Copyright 2000-2003
 * Wolfgang Denk, DENX Software Engineering, wd@denx.de.
 *
 * See file CREDITS for list of people who contributed to this
 * project.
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

#include <common.h>
#include <command.h>
#include <net.h>
#include <part.h>
#include <malloc.h>

int do_nanddisk(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	block_dev_desc_t *nanddisk_dev = NULL;
	extern int nanddisk_start;

	if (argc < 2)
		return CMD_RET_USAGE;

	if (strncmp(argv[1], "init", 4) == 0) {
		printf("init NANDDISK...\n");
		return nanddisk_init();
	}

	if (!nanddisk_start) {
		printf("please run 'ndisk init' first.\n");
		return 1;
	}

	if (strncmp(argv[1], "reset", 5) == 0) {
		printf("reset NANDDISK...\n");
		return nanddisk_reset();
	}

	if (strncmp(argv[1], "info", 4) == 0) {
		printf("NANDDISK info:\n");
		nanddisk_dev = get_dev("nanddisk", 0);
		if (!nanddisk_dev) {
			printf("no valid nanddisk init.\n");
			return 1;
		}
		printf("blocks count = %ld\n", nanddisk_dev->lba);
		printf("block size = %ld\n", nanddisk_dev->blksz);
		printf("firmware version = %s\n", nanddisk_dev->revision);
		return 0;
	}

	if (strcmp(argv[1], "read") == 0) {
		if (argc == 5) {
			unsigned long addr = simple_strtoul(argv[2], NULL, 16);
			unsigned long blk  = simple_strtoul(argv[3], NULL, 16);
			unsigned long cnt  = simple_strtoul(argv[4], NULL, 16);
			unsigned long n;
			printf("\nNANDDISK read: block # %ld, count %ld"
					"...\n", blk, cnt);
			nanddisk_dev = get_dev("nanddisk", 0);
			if (!nanddisk_dev) {
				printf("no valid nanddisk init.\n");
				return 1;
			}
			n = nanddisk_dev->block_read(0, blk, cnt,
					(ulong *)addr);
			printf("%ld blocks read: %s\n", n,
					(n == cnt) ? "OK" : "ERROR");
			if (n == cnt)
				return 0;
			return 1;
		}
	}


	if (strcmp(argv[1], "write") == 0) {
		if (argc == 5) {
			unsigned long addr = simple_strtoul(argv[2], NULL, 16);
			unsigned long blk  = simple_strtoul(argv[3], NULL, 16);
			unsigned long cnt  = simple_strtoul(argv[4], NULL, 16);
			unsigned long n;
			printf("\nNANDDISK write: block # %ld, count %ld"
					"...\n",  blk, cnt);
			nanddisk_dev = get_dev("nanddisk", 0);
			if (!nanddisk_dev) {
				printf("no valid nanddisk init.\n");
				return 1;
			}
			n = nanddisk_dev->block_write(0, blk, cnt,
					(ulong *)addr);
			printf("%ld blocks write: %s\n", n,
					(n == cnt) ? "OK" : "ERROR");
			if (n == cnt)
				return 0;
			return 1;
		}
	}

	return CMD_RET_USAGE;
}

U_BOOT_CMD(
	ndisk,	5,	1,	do_nanddisk,
	"NANDDISK firmware",
	"init - init nanddisk firmware.\n"
	"ndisk info - nanddisk information.\n"
	"ndisk reset - reset nand storage, all data will be lost.\n"
	"ndisk read addr blk# cnt - read `cnt' blocks starting at\n"
	"	block `blk#' to memory address `addr'\n"
	"ndisk write addr blk# cnt - write `cnt' blocks starting at\n"
	"	block `blk#' from memory address `addr'"
);
