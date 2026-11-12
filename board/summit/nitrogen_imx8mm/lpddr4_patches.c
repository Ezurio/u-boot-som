// SPDX-License-Identifier: GPL-2.0+
/*
 * DDR patching helpers for Nitrogen i.MX8MM.
 *
 * These patches apply size-specific updates on top of the 2GB DDR tables.
 */

#include <linux/types.h> 
#include <linux/sizes.h>
#include <linux/errno.h>
#include <asm/global_data.h>
#include <stdio.h>
#include "../common/imx-common.h"

DECLARE_GLOBAL_DATA_PTR;

enum nitrogen_imx8mm_ddr_patch_control {
	DDR_PATCH_1GB = 1,
	DDR_PATCH_2GB = 2,
	DDR_PATCH_4GB = 3,
};

#if defined(CONFIG_XPL_BUILD)

extern struct dram_timing_info dram_timing;

static const struct dram_cfg_param ddr_ddrc_cfg_1gb_patch[] = {
	{0x3d400000, 0xa1081020},
	{0x3d400020, 0x223},
	{0x3d40020c, 0x1f000000},
	{0x3d400204, 0x70707},
	{0x3d400214, 0x6060606},
	{0x3d400218, 0x6060606},
	{0x3d402020, 0x21},
	{0x3d403020, 0x21},
};

static const struct dram_cfg_param ddr_ddrphy_cfg_1gb_patch[] = {
	{0x00020018, 0x1},
};

static const u32 ddr_ddrphy_cfg_1gb_erase[] = {
	0x0001205f, 0x0001215f, 0x0001305f, 0x0001315f,
	0x0011205f, 0x0011215f, 0x0011305f, 0x0011315f,
	0x0021205f, 0x0021215f, 0x0021305f, 0x0021315f,
	0x0001204d, 0x0001214d, 0x0001304d, 0x0001314d,
	0x0011204d, 0x0011214d, 0x0011304d, 0x0011314d,
	0x0021204d, 0x0021214d, 0x0021304d, 0x0021314d,
	0x00012049, 0x00012149, 0x00013049, 0x00013149,
	0x00112049, 0x00112149, 0x00113049, 0x00113149,
	0x00212049, 0x00212149, 0x00213049, 0x00213149,
	0x00012043, 0x00012143, 0x00013043, 0x00013143,
	0x00112043, 0x00112143, 0x00113043, 0x00113143,
	0x00212043, 0x00212143, 0x00213043, 0x00213143,
};

static const u32 ddr_phy_pie_1gb_erase[] = {
	0x00012011, 0x00012012, 0x00012013, 0x00012018,
	0x00012002, 0x000120b2, 0x000121b4, 0x000122b4,
	0x000123b4, 0x000124b4, 0x000125b4, 0x000126b4,
	0x000127b4, 0x000128b4, 0x00013011, 0x00013012,
	0x00013013, 0x00013018, 0x00013002, 0x000130b2,
	0x000131b4, 0x000132b4, 0x000133b4, 0x000134b4,
	0x000135b4, 0x000136b4, 0x000137b4, 0x000138b4,
};

static const u32 ddr_fsp_1gb_erase[] = {
	0x0005402b,
	0x0005402c,
};

static const struct dram_cfg_param ddr_ddrc_cfg_4gb_patch[] = {
	{0x3d400000, 0xa3080020},
	{0x3d400200, 0x17},
};

static const struct dram_cfg_param ddr_fsp_4gb_patch[] = {
	{0x00054012, 0x310},
	{0x0005402c, 0x3},
};

/* The 2GB base tables are patched for the other variants */
static const struct ddr_patch ddr_set_1gb[] = {
	/* Erase what 1GB does not have, the value patches are for what is left */
	DDR_ERASE(DDR_TBL_PHY, ddr_ddrphy_cfg_1gb_erase),
	DDR_ERASE(DDR_TBL_PIE, ddr_phy_pie_1gb_erase),
	DDR_ERASE(DDR_TBL_FSP_ALL, ddr_fsp_1gb_erase),
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_1gb_patch),
	DDR_PATCH(DDR_TBL_PHY, ddr_ddrphy_cfg_1gb_patch),
};

static const struct ddr_patch ddr_set_4gb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_4gb_patch),
	DDR_PATCH(DDR_TBL_FSP_ALL, ddr_fsp_4gb_patch),
};

#define DDR_APPLY(set)	ddr_patch_set(&dram_timing, set, ARRAY_SIZE(set), apply)

/*
 * Put the 2GB base tables into the state required for a variant, or back
 * to the base state. Everything is done in place, a variant must be
 * reverted before the next one is applied.
 */
static void ddr_variant(u32 id, bool apply)
{
	switch (id) {
	case DDR_PATCH_1GB:
		DDR_APPLY(ddr_set_1gb);
		break;
	case DDR_PATCH_4GB:
		DDR_APPLY(ddr_set_4gb);
		break;
	default:
		/* 2GB base config, no patches needed */
		break;
	}
}

/* Tried from the largest to the smallest */
static const struct ddr_variant ddr_variants[] = {
	{ DDR_PATCH_4GB, SZ_4G, 0x10, "4GB" },
	{ DDR_PATCH_2GB, SZ_2G, 0x10, "2GB" },
	{ DDR_PATCH_1GB, SZ_1G, 0x10, "1GB" },
};

static const struct ddr_config ddr_config = {
	.timing = &dram_timing,
	.variants = ddr_variants,
	.num = ARRAY_SIZE(ddr_variants),
#if defined(CONFIG_NITROGEN_IMX8MM_1GB)
	.id = DDR_PATCH_1GB,
#elif defined(CONFIG_NITROGEN_IMX8MM_2GB)
	.id = DDR_PATCH_2GB,
#elif defined(CONFIG_NITROGEN_IMX8MM_4GB)
	.id = DDR_PATCH_4GB,
#endif
	.fuse_bank = 14,
	.fuse_word = 3,
	.patch = ddr_variant,
};

void nitrogen_imx8mm_dram_init(void)
{
	imx_ddr_init(&ddr_config);
}

#endif

/*
 * SPL: the size found by the DRAM init above goes to gd->ram_size, the
 * generic SPL_ATF code then fills the memory node of the device tree from
 * gd->dram[]. The dts node must have room for both banks.
 * U-Boot proper: the size is read back from the device tree SPL has patched.
 */
int board_phys_sdram_size(phys_size_t *size)
{
	if (!size)
		return -EINVAL;

	if (!IS_ENABLED(CONFIG_XPL_BUILD))
		return imx_dt_sdram_size(size);

	*size = gd->ram_size;

	return 0;
}
