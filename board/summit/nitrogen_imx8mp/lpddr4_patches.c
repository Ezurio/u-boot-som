// SPDX-License-Identifier: GPL-2.0+
/*
 * DDR patching helpers for Nitrogen i.MX8MP.
 *
 * These patches apply size-specific updates on top of the 4GB DDR tables.
 */

#include <linux/types.h> 
#include <linux/sizes.h>
#include <linux/errno.h>
#include <asm/global_data.h>
#include <stdio.h>
#include "../common/imx-common.h"

DECLARE_GLOBAL_DATA_PTR;

enum nitrogen_imx8mp_ddr_patch_control {
	DDR_PATCH_2GB_R1 = 1,
	DDR_PATCH_2GB_R2 = 2,
	DDR_PATCH_4GB = 3,
	DDR_PATCH_8GB = 4,
};

#if defined(CONFIG_XPL_BUILD)

extern struct dram_timing_info dram_timing;

static const struct dram_cfg_param ddr_fsp_common_2gb_patch[] = {
	{0x00054012, 0x110},
	{0x0005402c, 0x1},
};

#if defined(CONFIG_NITROGEN_IMX8MP_2GB_R1)
static const struct dram_cfg_param ddr_ddrc_cfg_2gb_r1_patch[] = {
	{0x3d400000, 0xa1080020},
	{0x3d400020, 0x1223},
	{0x3d400024, 0x186a000},
	{0x3d400064, 0x6100e0},
	{0x3d4000d0, 0xc003061c},
	{0x3d4000d4, 0x9e0000},
	{0x3d4000dc, 0xd4002d},
	{0x3d4000e0, 0x310000},
	{0x3d400100, 0x1a201b22},
	{0x3d400104, 0x60633},
	{0x3d40010c, 0xc0c000},
	{0x3d400110, 0xf04080f},
	{0x3d400114, 0x2040c0c},
	{0x3d400118, 0x1010007},
	{0x3d40011c, 0x402},
	{0x3d400130, 0x20600},
	{0x3d400134, 0xc100002},
	{0x3d400138, 0xe6},
	{0x3d400144, 0xa00050},
	{0x3d400180, 0x3200018},
	{0x3d400184, 0x28061a8},
	{0x3d400190, 0x497820a},
	{0x3d4001b4, 0x170a},
	{0x3d4000f4, 0x699},
	{0x3d400108, 0x70e1617},
	{0x3d400200, 0x1f},
};

static const struct dram_cfg_param ddr_ddrphy_cfg_2gb_r1_patch[] = {
	{0x000200c5, 0x19},
	{0x00020008, 0x320},
};

static const struct dram_cfg_param ddr_phy_pie_2gb_r1_patch[] = {
	{0x0002000b, 0x384},
	{0x0002000c, 0xc8},
	{0x0002000d, 0x7d0},
};

/* For FSP0 and FSP3 (2D) */
static const struct dram_cfg_param ddr_fsp0_and_2d_2gb_r1_patch[] = {
	{0x00054003, 0xc80},
	{0x00054019, 0x2dd4},
	{0x0005401a, 0x31},
	{0x0005401f, 0x2dd4},
	{0x00054020, 0x31},
	{0x00054032, 0xd400},
	{0x00054033, 0x312d},
	{0x00054038, 0xd400},
	{0x00054039, 0x312d},
};

/* 2GB R1 runs at 3200 instead of 4000, the other points are lower */
static void ddr_rate_2gb_r1(bool apply)
{
	struct dram_timing_info *t = &dram_timing;

	for (size_t i = 0; i < t->fsp_msg_num; i++) {
		if (t->fsp_msg[i].drate == (apply ? 4000 : 3200))
			t->fsp_msg[i].drate = apply ? 3200 : 4000;
	}
	if (t->fsp_table[0] == (apply ? 4000 : 3200))
		t->fsp_table[0] = apply ? 3200 : 4000;
}
#endif /* CONFIG_NITROGEN_IMX8MP_2GB_R1 */

static const struct dram_cfg_param ddr_ddrc_cfg_2gb_r2_patch[] = {
	{0x3d400000, 0xa1080020},
	{0x3d400200, 0x1f},
};

static const struct dram_cfg_param ddr_ddrc_cfg_8gb_patch[] = {
	{0x3d400064, 0x7a017c},
	{0x3d400138, 0x184},
	{0x3d400200, 0x18},
	{0x3d40021c, 0xf07},
	{0x3d402064, 0xc0026},
	{0x3d402138, 0x27},
	{0x3d403064, 0x3000a},
	{0x3d403138, 0xa},
};

/* The 4GB base tables are patched for the other variants */
#if defined(CONFIG_NITROGEN_IMX8MP_2GB_R1)
static const struct ddr_patch ddr_set_2gb_r1[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_2gb_r1_patch),
	DDR_PATCH(DDR_TBL_PHY, ddr_ddrphy_cfg_2gb_r1_patch),
	DDR_PATCH(DDR_TBL_PIE, ddr_phy_pie_2gb_r1_patch),
	DDR_PATCH(DDR_TBL_FSP_ALL, ddr_fsp_common_2gb_patch),
	DDR_PATCH(DDR_TBL_FSP(0), ddr_fsp0_and_2d_2gb_r1_patch),
	DDR_PATCH(DDR_TBL_FSP(3), ddr_fsp0_and_2d_2gb_r1_patch),
};
#endif

static const struct ddr_patch ddr_set_2gb_r2[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_2gb_r2_patch),
	DDR_PATCH(DDR_TBL_FSP_ALL, ddr_fsp_common_2gb_patch),
};

static const struct ddr_patch ddr_set_8gb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_8gb_patch),
};

#define DDR_APPLY(set)	ddr_patch_set(&dram_timing, set, ARRAY_SIZE(set), apply)

/*
 * Put the 4GB base tables into the state required for a variant, or back
 * to the base state. Everything is done in place, a variant must be
 * reverted before the next one is applied.
 */
static void ddr_variant(u32 id, bool apply)
{
	switch (id) {
#if defined(CONFIG_NITROGEN_IMX8MP_2GB_R1)
	case DDR_PATCH_2GB_R1:
		DDR_APPLY(ddr_set_2gb_r1);
		ddr_rate_2gb_r1(apply);
		break;
#endif
	case DDR_PATCH_2GB_R2:
		DDR_APPLY(ddr_set_2gb_r2);
		break;
	case DDR_PATCH_8GB:
		DDR_APPLY(ddr_set_8gb);
		break;
	default:
		/* 4GB base config, no patches needed */
		break;
	}
}

/* Tried from the largest to the smallest */
static const struct ddr_variant ddr_variants[] = {
	{ DDR_PATCH_8GB, SZ_8G, 0x18, "8GB" },
	{ DDR_PATCH_4GB, SZ_4G, 0x10, "4GB" },
	{ DDR_PATCH_2GB_R2, SZ_2G, 0x10, "2GB" },
};

#if defined(CONFIG_NITROGEN_IMX8MP_2GB_R1)
/* 2GB R1 is an old product that cannot be told from R2, config only */
static const struct ddr_variant ddr_manual[] = {
	{ DDR_PATCH_2GB_R1, SZ_2G, 0, "2GB R1" },
};
#endif

static const struct ddr_config ddr_config = {
	.timing = &dram_timing,
	.variants = ddr_variants,
	.num = ARRAY_SIZE(ddr_variants),
#if defined(CONFIG_NITROGEN_IMX8MP_2GB_R1)
	.manual = ddr_manual,
	.num_manual = ARRAY_SIZE(ddr_manual),
	.id = DDR_PATCH_2GB_R1,
#elif defined(CONFIG_NITROGEN_IMX8MP_2GB_R2)
	.id = DDR_PATCH_2GB_R2,
#elif defined(CONFIG_NITROGEN_IMX8MP_4GB)
	.id = DDR_PATCH_4GB,
#elif defined(CONFIG_NITROGEN_IMX8MP_8GB)
	.id = DDR_PATCH_8GB,
#endif
	.fuse_bank = 14,
	.fuse_word = 3,
	.patch = ddr_variant,
};

void nitrogen_imx8mp_dram_init(void)
{
	imx_ddr_init(&ddr_config);
}

#endif /* CONFIG_XPL_BUILD */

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

