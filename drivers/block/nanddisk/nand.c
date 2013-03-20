/*
 * Nanddisk firmware driver for CSR SiRFatlasVI
 *
 * Copyright (c) 2012 Cambridge Silicon Radio Limited, a CSR plc group company.
 *
 * Licensed under GPLv2 or later.
 */

#include <config.h>
#include <common.h>
#include <command.h>
#include <asm/errno.h>
#include <malloc.h>
#include <asm/arch/nand.h>
#include <asm/arch/rst.h>
#include <asm/arch/rsc.h>
#include <asm/arch/rom.h>
#include <asm/arch/gpio.h>
#include <asm/arch/clk.h>
#include <asm/arch/timer.h>
#include <asm/arch/uart.h>
#include "nanddisk.h"
#include <part.h>

#define NANDDISK_PRINTF(fmt, args...)	\
	debug_cond(CONFIG_NANDDISK_DEBUG, fmt, ##args)

static int nanddisk_resouce[] = {
	OST_MODULE_BASE,
	RESET_CONTROLLER_BASE,
	CLK_CTRL_BASE,
	RSC_BASE,
	GPIO_BASE,
	NAND_BASE,
	DMAC0_BASE,
	INT_BASE,
	UART1_MODULE_BASE,
	CONFIG_NANDDISK_CODE_PHYADDR,
};

block_dev_desc_t nanddisk_dev_desc;

#define BOOT_ZONE  0
#define FTL_ZONE   1
#define TOTAL_ZONE 2

#define UBOOT_UPDATE_BUF  0x01000000
#define MAX_UBOOT_SECOTR  8000
#define ZONE_MAGIC_BASE   0xabcd6700

/*
 * param area in uboot is 2K
*/
#define BOOT_IMAGE_SECURE_HEADER_SIZE 0x800

/*
 * linux can support max 4k sector size block device
*/
#define LINUX_MAX_SECTOR_SIZE_SHIFT   12

static u16 CHIP_ID;

unsigned nanddisk_start;
static unsigned boot_zone_size;

static struct NAND_CHIP_INFO nand_chip_info;
static unsigned zone_handle[TOTAL_ZONE];
static struct NAND_ZONE nand_zone[TOTAL_ZONE];
static unsigned nandboot;

static unsigned boot_zone_log_sector_start, boot_zone_log_sector_num;
static unsigned uboot_commit_flag_sector;
static unsigned sector_size_shift;
static PFN_NANDDISK_IOCTRL nanddisk_ioctrl
	= (PFN_NANDDISK_IOCTRL)CONFIG_NANDDISK_CODE_PHYADDR;

static int adjust_img_for_rand(uchar *pbImageAddr)
{
	unsigned int dwParamLen;
	unsigned int dwParamOffset;
	unsigned int dwParamEnd;

	if (pbImageAddr == NULL) {
		NANDDISK_PRINTF("%s: Parameter error: Image address is null\n",
			__func__);
		return -1;
	}

	/*
	 * To avoid the address is not DWORD aligned, we use byte to operate
	 * Check if it is valid image magic
	*/
	if ((pbImageAddr[20] != 0x53)
		|| (pbImageAddr[21] != 0x43)
		|| (pbImageAddr[22] != 0x53)
		|| (pbImageAddr[23] != 0x52)) {
		NANDDISK_PRINTF("%s: Can't find valid image magic, "
			"expect 0x53,0x43,0x53,0x52,"
			"actually 0x%x,0x%x,0x%x,0x%x\n",
			__func__,
			pbImageAddr[20], pbImageAddr[21],
			pbImageAddr[22], pbImageAddr[23]);
		return -1;
	} else {
		/*Check parameter end sign*/
		dwParamOffset = (pbImageAddr[0x0d] << 8) + pbImageAddr[0x0c];
		dwParamLen = (pbImageAddr[dwParamOffset+3] << 24)
			+ (pbImageAddr[dwParamOffset+2] << 16)
			+ (pbImageAddr[dwParamOffset+1] << 8)
			+ (pbImageAddr[dwParamOffset]);
		dwParamEnd = (pbImageAddr[dwParamOffset+dwParamLen+3] << 24)
			+ (pbImageAddr[dwParamOffset+dwParamLen+2] << 16)
			+ (pbImageAddr[dwParamOffset+dwParamLen+1] << 8)
			+ (pbImageAddr[dwParamOffset+dwParamLen]);

		if (0xFF44CCFF != dwParamEnd) {
			/* Check parameter end sign */
			NANDDISK_PRINTF("%s:Check parameter end sign fail,"
				"expect 0xFF44CCFF, actually 0x%x, "
				"ParamOffset = 0x%x,"
				"ParamLen = 0x%x\r\n",
				__func__,
				dwParamEnd, dwParamOffset, dwParamLen);
			return -1;
		} else {
			if ((dwParamOffset+dwParamLen+7) >=
				BOOT_IMAGE_SECURE_HEADER_SIZE) {
				/* Check if we exceed the header */
				NANDDISK_PRINTF("%s:We have no space to store"
					"RAND flag, ParamOffset = 0x%x, "
					"ParamLen = 0x%x\r\n", __func__,
					dwParamOffset, dwParamLen);
				return -1;
			} else {
				/*
				 * Write RAND flag just after
				 * parameter end flag, 'R', 'A', 'N','D'
				 */
				pbImageAddr[BOOT_IMAGE_SECURE_HEADER_SIZE - 4]
								= 0x52;
				pbImageAddr[BOOT_IMAGE_SECURE_HEADER_SIZE - 3]
								= 0x41;
				pbImageAddr[BOOT_IMAGE_SECURE_HEADER_SIZE - 2]
								= 0x4E;
				pbImageAddr[BOOT_IMAGE_SECURE_HEADER_SIZE - 1]
								= 0x44;
				return 0;
			}
		}
	}
}

static int nanddisk_io(unsigned sector, unsigned nsect, const void *buffer,
		int write)
{
	struct NAND_IO nand_io;
	static int uboot_sec_num;
	static uchar *uboot_write_map = (uchar *)UBOOT_UPDATE_BUF;
	static uchar *uboot_buf =
			(uchar *)(UBOOT_UPDATE_BUF + MAX_UBOOT_SECOTR);
	int i;

	if (write && sector >= boot_zone_log_sector_start &&
		sector + nsect <= boot_zone_log_sector_start +
					boot_zone_log_sector_num) {
		/*
		 * write to bootzone need specify handler, because:
		 * 1. in mlc block, sector write need be in order.
		 *    becuase of linux block buffers, the uboot write
		 *    sequence is disorder.
		 * 2. when update the new uboot, the current uboot
		 *    does not know the new one's size. so I add one
		 *    flag sector, if write to this flag sector, it
		 *    means the new uboot transfer has finished, and
		 *    we can commit it to nand chip.
		 */
		if (!uboot_sec_num) {
			NANDDISK_PRINTF("reset uboot write map.\n");
			memset(uboot_write_map, 0, MAX_UBOOT_SECOTR);
		}

		if (sector == uboot_commit_flag_sector) {
			unsigned int uboot_size, phy_sector_size;

			phy_sector_size =
				nand_chip_info.phy_bdev_info.byte_per_sector;
			nand_io.start_sector = boot_zone_log_sector_start;

			/* phy sector size align */
			uboot_size = uboot_sec_num << sector_size_shift;
			uboot_size = ALIGN(uboot_size, phy_sector_size);
			nand_io.sector_num = uboot_size >> sector_size_shift;
			nand_io.sector_buf = (void *)uboot_buf;
			NANDDISK_PRINTF("sync boot_zone, total %d sector.\n",
					nand_io.sector_num);

			for (i = 0; i < uboot_sec_num; i++) {
				if (!uboot_write_map[i]) {
					NANDDISK_PRINTF("err, sector %d "
						"is not valid.\n", i);
					return 0;
				}
			}

			uboot_sec_num = 0;

			/* For randomizer, we set a flag in parameter area */
			if (nand_chip_info.chip_feature.randmizer &&
				(CHIP_ID == 0x1501)) {
				if (!!adjust_img_for_rand(nand_io.sector_buf)) {
					NANDDISK_PRINTF("Adjust image failed,"
						"return false!\n");
					return -1;
				}
			}

			if (!nanddisk_ioctrl(MAP_HANDLE,
					NAND_IOCTRL_WRITE_SECTOR,
					&nand_io, sizeof(nand_io),
					NULL, 0, NULL))
				return -1;
		} else {
			for (i = sector - boot_zone_log_sector_start;
			    i < sector + nsect - boot_zone_log_sector_start;
			    i++) {
				memcpy(uboot_buf + (i << sector_size_shift),
					(void *)buffer, (1<<sector_size_shift));
				if (!uboot_write_map[i]) {
					uboot_write_map[i] = 1;
					uboot_sec_num++;
				} else {
					NANDDISK_PRINTF("%d is written mutiple"
						" time\n", i);
				}
				buffer += (1 << sector_size_shift);
			}
		}
	} else {
		nand_io.start_sector = sector;
		nand_io.sector_num = nsect;
		nand_io.sector_buf = (void *)buffer;

		if (!nanddisk_ioctrl(MAP_HANDLE, write ?
				NAND_IOCTRL_WRITE_SECTOR :
				NAND_IOCTRL_READ_SECTOR,
				&nand_io, sizeof(nand_io),
				NULL, 0, NULL)) {
			NANDDISK_PRINTF("%s:nanddisk_ioctrl(%s,%d,%d,0x%p) "
				"failed.\n", __func__, write ?
				"NAND_IOCTRL_WRITE_SECTOR" :
				"NAND_IOCTRL_READ_SECTOR", sector,
				nsect, buffer);
			return -1;
		}
	}

	return 0;
}

static int nand_io_sort(unsigned sector, lbaint_t nsect, const void *buffer,
	int write)
{
	unsigned cur_sec_num;

	if ((sector + nsect) > nanddisk_dev_desc.lba) {
		NANDDISK_PRINTF("nand: Beyond-end %s (%d %ld)\n",
			write ? "write" : "read", sector, nsect);
		return -1;
	}

	/* the part before boot zone shadow */
	if (nsect && sector < boot_zone_log_sector_start) {
		cur_sec_num = min(nsect, boot_zone_log_sector_start - sector);
		if (nanddisk_io(sector, cur_sec_num, buffer, write))
			return -1;
		sector += cur_sec_num;
		nsect -= cur_sec_num;
		buffer += cur_sec_num<<sector_size_shift;
	}

	/* the part in boot zone shadow, and within the boot zone */
	if (nsect && sector < boot_zone_log_sector_start +
				boot_zone_log_sector_num) {
		cur_sec_num = min(nsect, boot_zone_log_sector_start +
					boot_zone_log_sector_num - sector);
		if (nanddisk_io(sector, cur_sec_num, buffer, write))
			return -1;

		sector += cur_sec_num;
		nsect -= cur_sec_num;
		buffer += cur_sec_num<<sector_size_shift;
	}

	/* the part after zone shadow */
	if (nsect && sector >= boot_zone_log_sector_start +
				boot_zone_log_sector_num) {
		cur_sec_num = nsect;
		if (nanddisk_io(sector, cur_sec_num, buffer, write))
			return -1;
		sector += cur_sec_num;
		nsect -= cur_sec_num;
		buffer += cur_sec_num<<sector_size_shift;
	}

	return 0;
}

unsigned long nanddisk_read(int dev, unsigned long start, lbaint_t blkcnt,
		void *buffer)
{
	if (blkcnt == 0)
		return 0;

	if (nand_io_sort(start, blkcnt, buffer, 0)) {
		NANDDISK_PRINTF("nand read failed\n");
		return -1;
	}

	return blkcnt;
}

unsigned long nanddisk_write(int dev, unsigned long start, lbaint_t blkcnt,
		const void *buffer)
{
	if (blkcnt == 0)
		return 0;

	if (nand_io_sort(start, blkcnt, buffer, 1)) {
		NANDDISK_PRINTF("nand write failed!\n");
		return -1;
	}

	return blkcnt;
}

static int nand_reset(void)
{
	unsigned signatrue = NAND_RESET_CHIP_SIGNATURE;
	NANDDISK_PRINTF("resetting nand chip ...\n");
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_RESET_CHIP,
			&signatrue, sizeof(signatrue), NULL, 0, NULL)) {
		return -1;
	}
	NANDDISK_PRINTF("reset done.\n");
	return 0;
}

static int nand_format(void)
{
	unsigned flag;
	struct CREATE_ZONE create_zone;

	/* delete all existed zones */
	if (nand_reset()) {
		NANDDISK_PRINTF("nand_reset() failed.\n");
		return -1;
	}

	/* set chip mode again after reset nand */
	if (nand_chip_info.chip_feature.plane_num_bits ||
			nand_chip_info.chip_feature.interleave_num_bits)
		flag = CHIP_FLAG(CHIP_FLAG_PARALLEL_MODE,
				LINUX_MAX_SECTOR_SIZE_SHIFT);
	else
		flag = CHIP_FLAG(0, LINUX_MAX_SECTOR_SIZE_SHIFT);

	NANDDISK_PRINTF("set chip mode 0x%x\n", flag);
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_SET_CHIPMODE, &flag,
			sizeof(unsigned), NULL, 0, NULL)) {
		NANDDISK_PRINTF("struct NAND_IOCTRL_SET_CHIPMODE failed.\n");
		return -1;
	}

	NANDDISK_PRINTF("get chip info after set mode.\n");
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_GET_CHIPINFO, NULL, 0,
			&nand_chip_info, sizeof(struct NAND_CHIP_INFO), NULL)) {
		NANDDISK_PRINTF("struct NAND_IOCTRL_GET_CHIPINFO failed.\n");
		return -1;
	}

	NANDDISK_PRINTF("active chip info:\n");
	NANDDISK_PRINTF("  actived=0x%x\n", nand_chip_info.actived);
	NANDDISK_PRINTF("  chip_mode=0x%x\n", nand_chip_info.chip_mode);
	NANDDISK_PRINTF("  active blk info:\n");
	NANDDISK_PRINTF("    block_num=%d\n",
			nand_chip_info.active_bdev_info.block_num);
	NANDDISK_PRINTF("    sector_per_block=%d\n",
			nand_chip_info.active_bdev_info.sector_per_block);
	NANDDISK_PRINTF("    byte_per_sector=%d\n",
			nand_chip_info.active_bdev_info.byte_per_sector);
	NANDDISK_PRINTF("  io blk info:\n");
	NANDDISK_PRINTF("    block_num=%d\n",
			nand_chip_info.io_bdev_info.block_num);
	NANDDISK_PRINTF("    sector_per_block=%d\n",
			nand_chip_info.io_bdev_info.sector_per_block);
	NANDDISK_PRINTF("    byte_per_sector=%d\n",
			nand_chip_info.io_bdev_info.byte_per_sector);

	memset(&create_zone, 0, sizeof(create_zone));

	/* create boot zone */
	create_zone.start_block = 0;
	create_zone.log_block_num = 0;
	create_zone.size = boot_zone_size / NAND_SECTOR_SIZE_UNIT;
	create_zone.block_flag = 0;
	create_zone.block_flag |= nand_chip_info.chip_feature.randmizer ?
					BLOCK_FLAG_RANDMIZER : 0;
	create_zone.zone_flag = ZONE_FLAG_GUARANTEE_USABLE_SIZE;
	create_zone.type = BOOT_ZONE_TYPE;
	create_zone.magic = ZONE_MAGIC_BASE;
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_CREATE_ZONE, &create_zone,
			sizeof(struct CREATE_ZONE), &zone_handle[BOOT_ZONE],
			sizeof(unsigned), NULL)) {
		NANDDISK_PRINTF("boot zone create failed.\n");
		return -1;
	}

	if (!nanddisk_ioctrl(zone_handle[BOOT_ZONE], NAND_IOCTRL_GET_ZONEINFO,
			NULL, 0, &nand_zone[BOOT_ZONE],
			sizeof(struct NAND_ZONE), NULL)) {
		NANDDISK_PRINTF("failed to get bootzone info.\n");
		return -1;
	}

	/* create ftl zone */
	create_zone.start_block = nand_zone->active_block_num;
	create_zone.log_block_num = 0;
	create_zone.size = nand_chip_info.active_bdev_info.block_num -
				nand_zone->active_block_num;
	create_zone.block_flag =
		nand_chip_info.chip_mode & CHIP_FLAG_PARALLEL_MODE ?
			BLOCK_FLAG_PARALLEL_MODE : 0;
	create_zone.block_flag |=
			nand_chip_info.chip_feature.randmizer ?
			BLOCK_FLAG_RANDMIZER : 0;
	create_zone.zone_flag = 0;
	create_zone.type = FTL_ZONE_TYPE;
	create_zone.magic = ZONE_MAGIC_BASE+1;
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_CREATE_ZONE, &create_zone,
			sizeof(struct CREATE_ZONE), &zone_handle[FTL_ZONE],
			sizeof(unsigned), NULL)) {
		NANDDISK_PRINTF("ftl zone create failed.\n");
		return -1;
	}

	if (!nanddisk_ioctrl(zone_handle[FTL_ZONE], NAND_IOCTRL_GET_ZONEINFO,
			NULL, 0, &nand_zone[FTL_ZONE],
			sizeof(struct NAND_ZONE), NULL)) {
		NANDDISK_PRINTF("failed to get ftl info.\n");
		return -1;
	}
	return 0;
}

static uchar compute_log2(uint number)
{
	uchar log2 = 0;

	/* 1. SPECIAL CASE: 2 raised to any exponent never equals 0 */
	if (number == 0)
		return 0;

	/* 2. Keep dividing by 2 until the LSB is 1 */
	while (!(number & 0x000000001)) {
		number >>= 1;
		log2++;
	}

	if (number >> 1)
		return 0;

	return log2;
}

int nanddisk_init(void)
{
	unsigned  version;
	unsigned  enable;
	unsigned flag;
	unsigned zone;
	struct ADDRMAP *addr_map_nanddisk;
	struct ADDRMAP nanddisk_map_tbl[30];
	unsigned i;
	unsigned valid_zones = 1;
	struct ZONE_MAP zone_map;
	unsigned map_size;
	unsigned space_size;

	if (nanddisk_start) {
		NANDDISK_PRINTF("nanddisk init already!\n");
		return 0;
	}

	nandboot = 1;

	/* CHIP_ID |= (rCHIP_ID << 16) >> 16; */
	CHIP_ID = 0;

	NANDDISK_PRINTF("nanddisk_bin_start 0x%x, nanddisk_bin_end 0x%x\n",
		(unsigned)&nanddisk_bin_start,
		(unsigned)&nanddisk_bin_end);

	if (CONFIG_NANDDISK_CODE_SIZE < (unsigned)&nanddisk_bin_end -
			(unsigned)&nanddisk_bin_start) {
		NANDDISK_PRINTF("rsv size(0x%x) for nanddisk is not enough\n",
			CONFIG_NANDDISK_CODE_SIZE);
		return -1;
	}

	/* copy nanddisk code to its run work address */
	NANDDISK_PRINTF("copy nanddisk binary to address 0x%x, size 0x%x\n",
		CONFIG_NANDDISK_CODE_ADDR,
		(unsigned)&nanddisk_bin_end - (unsigned)&nanddisk_bin_start);
	memcpy((void *)CONFIG_NANDDISK_CODE_PHYADDR,
		(void *)&nanddisk_bin_start,
		(unsigned)&nanddisk_bin_end - (unsigned)&nanddisk_bin_start);

	NANDDISK_PRINTF("copy nanddisk binary finish!\n");
	/*
	 * should sync the icache with dcache here,
	 * I did not find existed cache functions in uboot.
	 */
	flush_dcache_all();

	space_size = CONFIG_NANDDISK_CODE_SIZE;
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_RUNTIME_INIT, &space_size,
			sizeof(unsigned), NULL, 0, NULL)) {
		NANDDISK_PRINTF("struct NAND_IOCTRL_RUNTIME_INIT failed.\n");
		return -1;
	}

	/* check the interface version */
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_GET_INTERFACE_VERSION,
		NULL, 0, &version, sizeof(unsigned), NULL)) {
		NANDDISK_PRINTF("get interface version failed.\n");
		return -1;
	}

	NANDDISK_PRINTF("nanddisk binary's interface version is %d\n", version);
	if (NANDDISK_INTERFACE_VERSION != version) {
		NANDDISK_PRINTF("interface ver mismatch (using version %d), "
			"please update your nanddisk.h file.",
			NANDDISK_INTERFACE_VERSION);
		return -1;
	}

	/* get binary version */
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_GET_VERSION, NULL, 0,
		&version, sizeof(unsigned), NULL)) {
		NANDDISK_PRINTF("NAND_IOCTRL_GET_VERSION failed.\n");
		return -1;
	}
	NANDDISK_PRINTF("nanddisk binary version is 0x%x\n", version);


	/* tell nanddisk the address map */
	memset(nanddisk_map_tbl, 0, sizeof(nanddisk_map_tbl));
	addr_map_nanddisk = nanddisk_map_tbl;
	i = 0;
	while (i < ARRAY_SIZE(nanddisk_resouce)) {
		addr_map_nanddisk->flag = 0;
		addr_map_nanddisk->pa = nanddisk_resouce[i];
		addr_map_nanddisk->va = (void *)nanddisk_resouce[i];
		addr_map_nanddisk->size = 0x100000;
		NANDDISK_PRINTF("va:0x%x, pa:0x%x, size:0x%x\n",
				addr_map_nanddisk->va,
				addr_map_nanddisk->pa,
				addr_map_nanddisk->size);
		addr_map_nanddisk++;
		i++;
	}

	if (!nanddisk_ioctrl(0, NAND_IOCTRL_NEW_ADDRESS_MAP, nanddisk_map_tbl,
		sizeof(nanddisk_map_tbl), NULL, 0, NULL)) {
		NANDDISK_PRINTF("NAND_IOCTRL_NEW_ADDRESS_MAP failed.\n");
		return -1;
	}

	/* enable nanddisk debug message */
	enable = 0;
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_ENABLE_MSG, &enable,
		sizeof(unsigned), NULL, 0, NULL)) {
		NANDDISK_PRINTF("NAND_IOCTRL_ENABLE_MSG failed.\n");
		return -1;
	}

	/* power on the nandchip */
	enable = 1;
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_POWER, &enable,
		sizeof(unsigned), NULL, 0, NULL)) {
		NANDDISK_PRINTF("NAND_IOCTRL_POWER failed.\n");
		return -1;
	}

	/* get chip info */
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_GET_CHIPINFO, NULL,
		0, &nand_chip_info, sizeof(struct NAND_CHIP_INFO), NULL)) {
		NANDDISK_PRINTF("struct NAND_IOCTRL_GET_CHIPINFO failed.\n");
		return -1;
	}

	if (nand_chip_info.chip_feature.randmizer && (CHIP_ID == 0x1501)) {
		boot_zone_size = (nand_chip_info.phy_bdev_info.sector_per_block
			* nand_chip_info.phy_bdev_info.byte_per_sector) * 15;
	} else {
		boot_zone_size = (nand_chip_info.phy_bdev_info.sector_per_block
			* nand_chip_info.phy_bdev_info.byte_per_sector) * 4;
	}
	if (boot_zone_size < CONFIG_UBOOT_COMMIT_FLAG_ADDR -
				nand_chip_info.io_bdev_info.byte_per_sector) {
		NANDDISK_PRINTF("commit flag addr(0x%x) is out of boot zone "
			"erea (0x%x)\n",
			CONFIG_UBOOT_COMMIT_FLAG_ADDR, boot_zone_size);
		boot_zone_size = CONFIG_UBOOT_COMMIT_FLAG_ADDR;
		NANDDISK_PRINTF("boot_zone_size has been adapt to commit "
			"flag address(0x%x)\n", boot_zone_size);
	}

	/* set chip mode */
	if (nand_chip_info.chip_feature.plane_num_bits ||
			nand_chip_info.chip_feature.interleave_num_bits)
		flag = CHIP_FLAG(CHIP_FLAG_PARALLEL_MODE,
				LINUX_MAX_SECTOR_SIZE_SHIFT);
	else
		flag = CHIP_FLAG(0, LINUX_MAX_SECTOR_SIZE_SHIFT);

	if (!nanddisk_ioctrl(0, NAND_IOCTRL_SET_CHIPMODE, &flag,
		sizeof(unsigned), NULL, 0, NULL)) {
		NANDDISK_PRINTF("NAND_IOCTRL_SET_CHIPMODE failed.\n");
		valid_zones = 0;
	} else {
		if (!nanddisk_ioctrl(0, NAND_IOCTRL_GET_CHIPINFO, NULL,
			0, &nand_chip_info,
			sizeof(struct NAND_CHIP_INFO), NULL)) {
			NANDDISK_PRINTF("NAND_IOCTRL_GET_CHIPINFO failed.\n");
			return -1;
		}
	}

	/* check this chip has been correctly zoned. */
	if (valid_zones) {
		i = 0;
		while (nanddisk_ioctrl(0, NAND_IOCTRL_OPEN_ZONE, &i, sizeof(i),
				&zone, sizeof(zone), NULL)) {
			nanddisk_ioctrl(zone, NAND_IOCTRL_GET_ZONEINFO, NULL,
				0, nand_zone, sizeof(struct NAND_ZONE), NULL);
			if (ZONE_MAGIC_BASE + i != nand_zone->magic) {
				NANDDISK_PRINTF("invalid zone magic.\n");
				valid_zones = 0;
			}
			i++;
		}
		NANDDISK_PRINTF("Totaly %d zones\n", i);
	}

	/* if this chip is invalid for uboot, format it */
	if (i != TOTAL_ZONE || !valid_zones) {
		NANDDISK_PRINTF("formating nand ...\n");
		if (nand_format()) {
			NANDDISK_PRINTF("format nand failed\n");
			return -1;
		}
	}

	/* get all zones' handle, and mount them */
	for (i = 0; i < TOTAL_ZONE; i++) {
		if (nanddisk_ioctrl(0, NAND_IOCTRL_OPEN_ZONE, &i,
				sizeof(i), &zone_handle[i],
				sizeof(unsigned), NULL)) {
			if (nanddisk_ioctrl(zone_handle[i],
					NAND_IOCTRL_MOUNT_ZONE, NULL, 0,
					NULL, 0, NULL)) {
				nanddisk_ioctrl(zone_handle[i],
					NAND_IOCTRL_GET_ZONEINFO, NULL, 0,
					&nand_zone[i], sizeof(struct NAND_ZONE),
					NULL);
			} else {
				NANDDISK_PRINTF("NAND_IOCTRL_MOUNT_ZONE for "
					"zone %d failed.\r\n", i);
				return -1;
			}
		} else {
			NANDDISK_PRINTF("struct NAND_IOCTRL_OPEN_ZONE for "
					"zone %d failed.\r\n", i);
			return -1;
		}
	}

	sector_size_shift =
		compute_log2(nand_chip_info.io_bdev_info.byte_per_sector);
	NANDDISK_PRINTF("sector size shift=%d\n", sector_size_shift);

	uboot_commit_flag_sector =
		(CONFIG_UBOOT_COMMIT_FLAG_ADDR >> sector_size_shift);
	NANDDISK_PRINTF("uboot_commit_flag_sector=%d\n",
		uboot_commit_flag_sector);

	/* init the boot zone boundary variables */
	boot_zone_log_sector_start = 1;
	NANDDISK_PRINTF("boot_zone_log_sector_start=%d\n",
		boot_zone_log_sector_start);
	boot_zone_log_sector_num = uboot_commit_flag_sector -
				boot_zone_log_sector_start + 1;

	/* set zone map */
	if (!nanddisk_ioctrl(0, NAND_IOCTRL_GET_ZONEMAP_SIZE, NULL, 0,
			&map_size, sizeof(map_size), NULL)) {
		NANDDISK_PRINTF("struct NAND_IOCTRL_GET_ZONEMAP_SIZE failed\n");
		return -1;
	}
	NANDDISK_PRINTF("map size is %d\n", map_size);

	if (!map_size) {
		zone_map.priority = 5;
		zone_map.start = boot_zone_log_sector_start;
		zone_map.sector_num = boot_zone_log_sector_num;
		if (!nanddisk_ioctrl(zone_handle[BOOT_ZONE],
				NAND_IOCTRL_SET_ZONEMAP, &zone_map,
				sizeof(zone_map), NULL, 0, NULL)) {
			NANDDISK_PRINTF("NAND_IOCTRL_SET_ZONEMAP failed.\n");
			return -1;
		}

		zone_map.priority = 4;
		zone_map.start = 0;
		zone_map.sector_num = nand_zone[FTL_ZONE].log_block_num *
			nand_zone[FTL_ZONE].io_bdev_info.sector_per_block;
		if (!nanddisk_ioctrl(zone_handle[FTL_ZONE],
				NAND_IOCTRL_SET_ZONEMAP, &zone_map,
				sizeof(zone_map), NULL, 0, NULL)) {
			NANDDISK_PRINTF("NAND_IOCTRL_SET_ZONEMAP failed.\n");
			return -1;
		}
	}

	memset(&nanddisk_dev_desc, 0, sizeof(struct block_dev_desc));
	nanddisk_dev_desc.if_type = IF_TYPE_SATA;
	nanddisk_dev_desc.dev = 0;
	nanddisk_dev_desc.part_type = PART_TYPE_UNKNOWN;
	nanddisk_dev_desc.type = DEV_TYPE_HARDDISK;
	nanddisk_dev_desc.lba =
		nand_zone[FTL_ZONE].log_block_num *
		nand_zone[FTL_ZONE].io_bdev_info.sector_per_block;
	nanddisk_dev_desc.blksz = 1 << sector_size_shift;
	nanddisk_dev_desc.block_read = nanddisk_read;
	nanddisk_dev_desc.block_write = nanddisk_write;
	sprintf(nanddisk_dev_desc.revision, "%x", version);

	NANDDISK_PRINTF("log_block_num = %d\n",
		nand_zone[FTL_ZONE].log_block_num);
	NANDDISK_PRINTF("io_bdev_info.sector_per_block = %d\n",
		nand_zone[FTL_ZONE].io_bdev_info.sector_per_block);
	NANDDISK_PRINTF("nanddisk_dev_desc.lba = %ld\n",
		nanddisk_dev_desc.lba);
	NANDDISK_PRINTF("size of nanddisk_dev_desc.lba = %d\n",
		sizeof(nanddisk_dev_desc.lba));

	nanddisk_start = 1;

	return 0;
}

#ifdef CONFIG_PARTITIONS
block_dev_desc_t *nanddisk_get_dev(int dev)
{
	return &nanddisk_dev_desc;
}
#endif

int nanddisk_reset(void)
{
	/* Prompt string for user input */
	char prompt[] = "[input 'yes' to confirm]:";
	extern char console_buffer[];

	if (!nandboot) {
		NANDDISK_PRINTF("err: this command can be used when you "
			"use nand as boot device.\n");
		return -1;
	}

	NANDDISK_PRINTF("this is a very dangers command. all data in nand "
		"will be lost.\n");
	NANDDISK_PRINTF("are you sure to do the reset?\n");
	if (readline(prompt) && !strcmp(console_buffer, "yes")) {
		if (nand_reset()) {
			NANDDISK_PRINTF("nand_reset() failed.\n");
			return -1;
		} else {
			NANDDISK_PRINTF("please reset the device.\n");
		}
	} else {
		NANDDISK_PRINTF("cancelled the reset.\n");
	}

	return 0;
}
