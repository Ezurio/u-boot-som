#ifndef _IMX_COMMON_H_
#define _IMX_COMMON_H_

#include <linux/types.h>
#include <linux/kernel.h>
#include <asm/arch/ddr.h>

void patch_ddr(struct dram_cfg_param *data, int data_size, 
	struct dram_cfg_param *patch, int patch_size);

int erase_ddr(struct dram_cfg_param *data, int data_size,
	u32 *regs_to_erase, int erase_size);

int erase_ddr_keep(struct dram_cfg_param *data, int data_size,
		   const u32 *regs_to_erase, int erase_size);

int restore_ddr(struct dram_cfg_param *data, int data_size,
		const u32 *regs_to_erase, int erase_size);

/* The table of the DDR timing info a patch is for */
enum ddr_table {
	DDR_TBL_DDRC,
	DDR_TBL_PHY,
	DDR_TBL_PIE,
	DDR_TBL_FSP_ALL,
	DDR_TBL_FSPCFG0 = 8,	/* i.MX9 DDRC settings of a FSP, use DDR_TBL_FSPCFG() */
	DDR_TBL_FSP0 = 16,	/* use DDR_TBL_FSP() */
};

#define DDR_TBL_FSP(n)		(DDR_TBL_FSP0 + (n))
#define DDR_TBL_FSPCFG(n)	(DDR_TBL_FSPCFG0 + (n))

/* Either register values to write (cfg) or registers to drop (erase) */
struct ddr_patch {
	u8 table;
	u8 num;
	const struct dram_cfg_param *cfg;
	const u32 *erase;
};

#define DDR_PATCH(tbl, arr) \
	{ .table = (tbl), .num = ARRAY_SIZE(arr), .cfg = (arr) }
#define DDR_ERASE(tbl, arr) \
	{ .table = (tbl), .num = ARRAY_SIZE(arr), .erase = (arr) }

/*
 * Apply a set of patches to the tables in place, or take it back with
 * apply false. A set must be taken back before another one is applied.
 */
void ddr_patch_set(struct dram_timing_info *t, const struct ddr_patch *set,
		   int num, bool apply);

int imx_dt_sdram_size(phys_size_t *size);

/* A DRAM the board can have, id is the value of the memory fuse for it */
struct ddr_variant {
	u8 id;
	phys_size_t size;
	u16 mr8;		/* density, the type bits are ignored */
	const char *name;
};

struct ddr_config {
	struct dram_timing_info *timing;
	/* Tried in this order by the autodetect, so largest first */
	const struct ddr_variant *variants;
	int num;
	/* Cannot be detected, only selected by the config or the fuse */
	const struct ddr_variant *manual;
	int num_manual;
	u8 id;			/* variant selected by the config, 0 is none */
	/* Where the memory fuse is, i.MX8M only */
	u8 fuse_bank;
	u8 fuse_word;
	/* Put the tables into the state of a variant, or back to the base */
	void (*patch)(u32 id, bool apply);
	/* Optional, bring the DDR back to reset after a failed autodetect try */
	void (*reset)(void);
};

/*
 * Initialize the DDR of the variant given by the config, else by the memory
 * fuse (i.MX8M only), else by the autodetect (read the mode registers,
 * compare with the variants), and set gd->ram_size. The variants differ from
 * the base tables by patches.
 */
void imx_ddr_init(const struct ddr_config *cfg);

/* Power cycle the DDRMIX, for ddr_config.reset on i.MX9 */
void imx9_ddr_reset(void);

#endif /* _IMX_COMMON_H_ */
