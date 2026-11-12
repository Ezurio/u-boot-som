// SPDX-License-Identifier: GPL-2.0+
/*
 * NXP eMMC Common boot 
 *
 * Copyright (C) 2023 Ezurio
 *
 */
#include <env.h>
#include <fdtdec.h>
#include <fuse.h>
#include <mmc.h>
#include <env_internal.h>
#include <linux/sizes.h>
#include <net-common.h> 

#include <asm/armv8/mmu.h>
#include <asm/mach-imx/boot_mode.h>
#include <asm/arch/ddr.h>
#include <asm/arch/sys_proto.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <linux/delay.h>

#include "imx-common.h"

DECLARE_GLOBAL_DATA_PTR;

void set_serial_number(void)
{
	char serialbuf[13];
	unsigned char mac[8];

	if (!IS_ENABLED(CONFIG_USB_GADGET))
		return;

	if (env_get("serial#"))
		return;

	imx_get_mac_from_fuse(0, mac);
	if (!is_valid_ethaddr(mac)) {
		printf("fuse not set, can't set serial number\n");
		return;
	}

	snprintf(serialbuf, sizeof(serialbuf),
		 "%02x%02x%02x%02x%02x%02x", mac[0],
		 mac[1], mac[2], mac[3],
		 mac[4], mac[5]);
	printf("serial: %s\n", serialbuf);
	env_set("serial#", serialbuf);
}

static int __maybe_unused emmc_get_boot_side(int dev)
{
	struct mmc *mmc;

	mmc = find_mmc_device(dev);
	if (!mmc)
		return 0;

	if (!mmc_getcd(mmc))
		mmc->has_init = 0;

	if (mmc_init(mmc))
		return 0;

	if (IS_SD(mmc))
		return 0;

	return EXT_CSD_EXTRACT_BOOT_PART(mmc->part_config);
}

#if IS_ENABLED(CONFIG_ENV_IS_IN_FAT) || IS_ENABLED(CONFIG_ENV_IS_IN_MMC)
int board_mmc_get_env_dev(int devno)
{
	return devno;
}

#ifdef CONFIG_ENV_MMC_EMMC_HW_PARTITION
uint mmc_get_env_part(struct mmc *mmc)
{
	enum boot_device bdev = get_boot_device();
	int devno;

	switch (bdev) {
	case SD1_BOOT:
	case SD2_BOOT:
	case SD3_BOOT:
		return CONFIG_ENV_MMC_EMMC_HW_PARTITION;

	case MMC1_BOOT:
	case MMC2_BOOT:
	case MMC3_BOOT:
		devno = bdev - MMC1_BOOT;
		return emmc_get_boot_side(devno);

	default:
		return 0;
	}
}
#endif
#endif

enum env_location env_get_location(enum env_operation op, int prio)
{
	u32 bdev = get_boot_device();

	if (prio)
		return ENVL_UNKNOWN;

	switch (bdev) {
#if CONFIG_IS_ENABLED(ENV_IS_IN_FAT)
	case SD1_BOOT:
	case SD2_BOOT:
	case SD3_BOOT:
		return ENVL_FAT;
#endif

#if CONFIG_IS_ENABLED(ENV_IS_IN_MMC)
	case MMC1_BOOT:
	case MMC2_BOOT:
	case MMC3_BOOT:
		return ENVL_MMC;
#endif

#if CONFIG_IS_ENABLED(ENV_IS_IN_NAND)
	case NAND_BOOT:
		return ENVL_NAND;
#endif

	default:
		return ENVL_NOWHERE;
	}
}

void set_bootside(void)
{
	enum boot_device bdev = get_boot_device();
	int devno, side;
	const char *side_str;

	switch (bdev) {
#if (CONFIG_BOOTDELAY <= 0)
	case USB_BOOT:
		bdev = SD2_BOOT;
		fallthrough;
#endif

	case SD1_BOOT:
	case SD2_BOOT:
	case SD3_BOOT:
		devno = bdev - SD1_BOOT;
		env_set_ulong("mmcdev", devno);
		env_set("boot_src", "sd");
		env_set("bootside", "a");
		printf("Booting from SD, side a\n");
		break;

	case MMC1_BOOT:
	case MMC2_BOOT:
	case MMC3_BOOT:
		devno = bdev - MMC1_BOOT;
		env_set_ulong("mmcdev", devno);
		env_set("boot_src", "emmc");
		side = emmc_get_boot_side(devno);
		env_set("bootside", side == 2 ? "b" : "a");
		printf("Booting from eMMC, side %s\n", side == 2 ? "b" : "a");
		break;

	case NAND_BOOT:
		env_set("mmcdev", NULL);
		env_set("boot_src", "nand");
		side_str = env_get("bootside");
		if (!side_str) {
			side_str = "a";
			env_set("bootside", side_str);
		}
		printf("Booting from NAND, side %s\n", side_str);
		break;

	default:
		break;
	}

	if (gd->flags & GD_FLG_ENV_DEFAULT) {
		puts("Saving default environment...\n");
		env_save();
	}
}

void patch_ddr(struct dram_cfg_param *data, int data_size, 
	struct dram_cfg_param *patch, int patch_size)
{
	int i, j;
	int start_pos = 0;
	bool found;

	for (i = 0; i < patch_size; i++) {
		found = false;
		/* Start search from last found position since registers are in order */
		for (j = start_pos; j < data_size; j++) {
			if (data[j].reg == patch[i].reg) {
				data[j].val = patch[i].val;
				start_pos = j + 1;
				found = true;
				break;
			}
		}
		if (!found) {
			printf("DDR patch error: register 0x%x not found in data\n", 
			       patch[i].reg);
		}
	}
}

int erase_ddr(struct dram_cfg_param *data, int data_size,
	u32 *regs_to_erase, int erase_size)
{
	int i, j, k;
	int end_pos = data_size - 1;
	bool found;

	/* Iterate backwards to erase from end */
	for (i = erase_size - 1; i >= 0; i--) {
		found = false;
		/* Search backwards from last found position since registers are in order */
		for (j = end_pos; j >= 0; j--) {
			if (data[j].reg == regs_to_erase[i]) {
				/* Shift remaining elements down */
				for (k = j; k < data_size - 1; k++) {
					data[k] = data[k + 1];
				}
				data_size--;
				end_pos = j - 1;  /* Next search ends before current position */
				found = true;
				break;
			}
		}
		if (!found) {
			printf("DDR erase warning: register 0x%x not found in data\n", 
			       regs_to_erase[i]);
		}
	}
	
	return data_size;
};

/*
 * The DDR tables are too big to keep a second copy of them in SRAM, so a set
 * of patches is applied to them in place. The values it replaces are kept in
 * ddr_saved[], which allows to take the set back.
 */
#define DDR_SAVED_MAX	80

static u32 ddr_saved[DDR_SAVED_MAX];

/* Write the values of a patch into a table, or put the saved ones back */
static void ddr_patch_values(struct dram_cfg_param *data, int data_size,
			     const struct ddr_patch *p, u32 *saved, bool apply)
{
	int i, j;
	int start_pos = 0;

	for (i = 0; i < p->num; i++) {
		/* Registers are in order, continue after the last one found */
		for (j = start_pos; j < data_size; j++) {
			if (data[j].reg == p->cfg[i].reg)
				break;
		}
		if (j == data_size) {
			printf("DDR patch error: register 0x%x not found in data\n",
			       p->cfg[i].reg);
			continue;
		}

		if (apply) {
			saved[i] = data[j].val;
			data[j].val = p->cfg[i].val;
		} else {
			data[j].val = saved[i];
		}
		start_pos = j + 1;
	}
}

static void ddr_patch_table(struct dram_cfg_param *data, unsigned int *num,
			    const struct ddr_patch *p, u32 **saved, bool apply)
{
	if (p->erase) {
		*num = apply ? erase_ddr_keep(data, *num, p->erase, p->num) :
			       restore_ddr(data, *num, p->erase, p->num);
		return;
	}

	if (*saved + p->num > ddr_saved + DDR_SAVED_MAX) {
		puts("DDR patch error: no room for the replaced values\n");
		return;
	}

	ddr_patch_values(data, *num, p, *saved, apply);
	*saved += p->num;
}

void ddr_patch_set(struct dram_timing_info *t, const struct ddr_patch *set,
		   int num, bool apply)
{
	u32 *saved = ddr_saved;
	unsigned int i;
	int n;

	for (n = 0; n < num; n++) {
		const struct ddr_patch *p = &set[n];

		switch (p->table) {
		case DDR_TBL_DDRC:
			ddr_patch_table(t->ddrc_cfg, &t->ddrc_cfg_num, p,
					&saved, apply);
			break;
		case DDR_TBL_PHY:
			ddr_patch_table(t->ddrphy_cfg, &t->ddrphy_cfg_num, p,
					&saved, apply);
			break;
		case DDR_TBL_PIE:
			ddr_patch_table(t->ddrphy_pie, &t->ddrphy_pie_num, p,
					&saved, apply);
			break;
		default:
#if defined(CONFIG_ARCH_IMX9)
			/* Fixed size table without a count, erase is not possible */
			if (p->table >= DDR_TBL_FSPCFG0 && p->table < DDR_TBL_FSP0) {
				i = p->table - DDR_TBL_FSPCFG0;
				if (t->fsp_cfg && i < t->fsp_cfg_num) {
					unsigned int num = ARRAY_SIZE(t->fsp_cfg[i].ddrc_cfg);

					ddr_patch_table(t->fsp_cfg[i].ddrc_cfg, &num,
							p, &saved, apply);
				}
				break;
			}
#endif
			for (i = 0; i < t->fsp_msg_num; i++) {
				if (p->table != DDR_TBL_FSP_ALL &&
				    p->table != DDR_TBL_FSP(i))
					continue;
				ddr_patch_table(t->fsp_msg[i].fsp_cfg,
						&t->fsp_msg[i].fsp_cfg_num, p,
						&saved, apply);
			}
			break;
		}
	}
}

/*
 * Same as erase_ddr(), but the erased entries are moved behind the end of
 * the shortened table instead of being dropped, so restore_ddr() can put
 * them back. The reg of a moved entry holds its original position, the reg
 * itself is taken from regs_to_erase[] when restoring. All the registers
 * must be present in the table.
 */
int erase_ddr_keep(struct dram_cfg_param *data, int data_size,
		   const u32 *regs_to_erase, int erase_size)
{
	struct dram_cfg_param tmp;
	int i, j, k;
	int end_pos = data_size - 1;

	for (i = erase_size - 1; i >= 0; i--) {
		for (j = end_pos; j >= 0; j--) {
			if (data[j].reg != regs_to_erase[i])
				continue;

			tmp = data[j];
			for (k = j; k < data_size - 1; k++)
				data[k] = data[k + 1];
			data[--data_size].val = tmp.val;
			data[data_size].reg = j;
			end_pos = j - 1;
			break;
		}
		if (j < 0) {
			printf("DDR erase warning: register 0x%x not found in data\n",
			       regs_to_erase[i]);
		}
	}

	return data_size;
}

/* Undo erase_ddr_keep() using the same regs_to_erase[]. */
int restore_ddr(struct dram_cfg_param *data, int data_size,
		const u32 *regs_to_erase, int erase_size)
{
	struct dram_cfg_param tmp;
	int i, k, pos;

	for (i = 0; i < erase_size; i++) {
		pos = data[data_size].reg;
		tmp.reg = regs_to_erase[i];
		tmp.val = data[data_size].val;
		for (k = data_size; k > pos; k--)
			data[k] = data[k - 1];
		data[pos] = tmp;
		data_size++;
	}

	return data_size;
}

#if defined(CONFIG_XPL_BUILD)
static const struct ddr_variant *ddr_find(const struct ddr_config *cfg, u32 id)
{
	int i;

	for (i = 0; i < cfg->num; i++) {
		if (cfg->variants[i].id == id)
			return &cfg->variants[i];
	}

	for (i = 0; i < cfg->num_manual; i++) {
		if (cfg->manual[i].id == id)
			return &cfg->manual[i];
	}

	return NULL;
}

#if defined(CONFIG_ARCH_IMX9)
#define SRC_DDRC_SW_CTRL		0x44461020
#define SRC_DDRPHY_SINGLE_RESET_SW_CTRL	0x44461424

void imx9_ddr_reset(void)
{
	/* Clear PwrOkIn via DDRMIX register */
	setbits_32(SRC_DDRPHY_SINGLE_RESET_SW_CTRL, BIT(0));
	/* Power off the DDRMIX */
	setbits_32(SRC_DDRC_SW_CTRL, BIT(31));

	udelay(50);

	/* Power up the DDRMIX */
	clrbits_32(SRC_DDRC_SW_CTRL, BIT(31));
	setbits_32(SRC_DDRC_SW_CTRL, BIT(0));
	udelay(10);
	clrbits_32(SRC_DDRC_SW_CTRL, BIT(0));
	udelay(10);
}

/*
 * ddr_init() raises the turnaround times of these two registers in the FSP
 * tables once the DDR is trained, see update_umctl2_rank_space_setting().
 * A failed try must not leave its values behind.
 */
static void ddr_trained_regs(struct dram_timing_info *t, bool save)
{
	static struct { u32 cfg0, cfg4; } saved[4];
	unsigned int i, j;

	for (i = 0; i < min(t->fsp_cfg_num, ARRAY_SIZE(saved)); i++) {
		struct dram_cfg_param *c = t->fsp_cfg[i].ddrc_cfg;

		for (j = 0; j < ARRAY_SIZE(t->fsp_cfg->ddrc_cfg); j++) {
			u32 *keep;

			switch (c[j].reg) {
			case REG_DDR_TIMING_CFG_0:
				keep = &saved[i].cfg0;
				break;
			case REG_DDR_TIMING_CFG_4:
				keep = &saved[i].cfg4;
				break;
			default:
				continue;
			}

			if (save)
				*keep = c[j].val;
			else
				c[j].val = *keep;
		}
	}
}
#else
static void ddr_trained_regs(struct dram_timing_info *t, bool save)
{
}
#endif

/* Try the variants in turn and keep the DDR initialized as the one found */
static const struct ddr_variant *ddr_autodetect(const struct ddr_config *cfg)
{
	int i;

	for (i = 0; i < cfg->num; i++) {
		const struct ddr_variant *v = &cfg->variants[i];

		printf("DDR: trying %s\n", v->name);
		cfg->patch(v->id, true);
		ddr_trained_regs(cfg->timing, true);

		if (!ddr_init(cfg->timing)) {
			u32 mr8 = lpddr4_mr_read(1, 8) & 0xff;

			debug("DDR: MR8=0x%02x\n", mr8);

			if ((mr8 & 0xfc) == v->mr8) {
				printf("DDR: found %s\n", v->name);
				return v;
			}
		}

		ddr_trained_regs(cfg->timing, false);
		cfg->patch(v->id, false);
		if (cfg->reset)
			cfg->reset();
	}

	puts("DDR: No suitable DRAM found, using the smallest\n");

	return NULL;
}

void imx_ddr_init(const struct ddr_config *cfg)
{
	const struct ddr_variant *v;
	bool done = false;
	u32 ctrl = 0;

	if (cfg->id) {
		v = ddr_find(cfg, cfg->id);
	} else {
		/* The memory fuse is only defined for the i.MX8M boards */
		if (!IS_ENABLED(CONFIG_ARCH_IMX9))
			fuse_read(cfg->fuse_bank, cfg->fuse_word, &ctrl);

		v = ddr_find(cfg, ctrl & 0xff);
		/* Nothing to detect with a single variant */
		if (!v && cfg->num > 1) {
			v = ddr_autodetect(cfg);
			done = v;
		}
		if (!v)
			v = &cfg->variants[cfg->num - 1];
	}
	if (!done) {
		cfg->patch(v->id, true);
		ddr_init(cfg->timing);
	}

	gd->ram_size = v->size;
}
#endif

#if !defined(CONFIG_XPL_BUILD)
/*
 * The i.MX8M memory map has fixed DRAM1 and DRAM2 entries sized for the
 * largest board. Only the entries that have a bank are rewritten by
 * enable_caches(), so size them to the RAM there is, or drop them, to not map
 * what is not there. DRAM1 is at most 3GB as it can't cross 4GB.
 */
#define IMX_DRAM1_MAX	(SZ_4G - SZ_1G)

static void imx_fit_dram_map(phys_size_t size)
{
	struct mm_region *region;

	for (region = mem_map; region->size || region->attrs; region++) {
		if (region->phys == CFG_SYS_SDRAM_BASE)
			region->size = min_t(phys_size_t, size, IMX_DRAM1_MAX);
		else if (region->phys != SZ_4G)
			continue;
		else if (size > IMX_DRAM1_MAX)
			region->size = size - IMX_DRAM1_MAX;
		else
			memset(region, 0, sizeof(*region));
	}
}

/*
 * SPL has put the detected banks into the control device tree, the total
 * size of them is the RAM there is. gd->dram[] is filled again later by
 * dram_init_banksize().
 */
int imx_dt_sdram_size(phys_size_t *size)
{
	int bank, ret;

	memset(gd->dram, 0, sizeof(gd->dram));
	ret = fdtdec_setup_memory_banksize();
	if (ret)
		return ret;

	*size = 0;
	for (bank = 0; bank < CONFIG_NR_DRAM_BANKS; bank++)
		*size += gd->dram[bank].size;

	if (!*size)
		return -EINVAL;

	imx_fit_dram_map(*size);

	return 0;
}
#endif
