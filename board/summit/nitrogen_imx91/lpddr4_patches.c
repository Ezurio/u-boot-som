// SPDX-License-Identifier: GPL-2.0+
/*
 * DDR patching for Nitrogen i.MX91.
 *
 * The 2GB tables are the base, the smaller DRAMs only differ in the DDRC
 * settings that depend on the density.
 */

#include <linux/kernel.h>
#include <linux/sizes.h>
#include <asm/arch/ddr.h>
#include "../common/imx-common.h"

enum nitrogen_imx91_ddr_variant {
	DDR_VARIANT_2GB = 1,
	DDR_VARIANT_1GB,
	DDR_VARIANT_512MB,
};

static const struct dram_cfg_param ddr_ddrc_cfg_1gb_patch[] = {
	{0x4e300000, 0x8000bf},
	{0x4e300080, 0x80000412},
};

static const struct dram_cfg_param ddr_fsp0_ddrc_cfg_1gb_patch[] = {
	{0x4e300100, 0x13542110},
	{0x4e300108, 0x636E88CC},
	{0x4e300254, 0x00A000A0},
	{0x4e300304, 0x00A0180C},
};

static const struct dram_cfg_param ddr_fsp1_ddrc_cfg_1gb_patch[] = {
	{0x4e300100, 0x010A1100},
	{0x4e300108, 0xBABA0068},
	{0x4e300254, 0x004C004C},
};

static const struct dram_cfg_param ddr_fsp2_ddrc_cfg_1gb_patch[] = {
	{0x4e300100, 0x00051000},
	{0x4e300108, 0x6E620A48},
	{0x4e300254, 0x00240024},
};

static const struct dram_cfg_param ddr_ddrc_cfg_512mb_patch[] = {
	{0x4e300000, 0x80009f},
	{0x4e300080, 0x80000312},
};

static const struct dram_cfg_param ddr_fsp0_ddrc_cfg_512mb_patch[] = {
	{0x4e300100, 0x134D2110},
	{0x4e300254, 0x00640064},
	{0x4e300304, 0x0064180C},
};

static const struct dram_cfg_param ddr_fsp1_ddrc_cfg_512mb_patch[] = {
	{0x4e300100, 0x01061100},
	{0x4e300108, 0xBABA4068},
	{0x4e300254, 0x002E002E},
};

static const struct dram_cfg_param ddr_fsp2_ddrc_cfg_512mb_patch[] = {
	{0x4e300100, 0x00031000},
	{0x4e300108, 0x6E621A48},
	{0x4e300254, 0x00150015},
};

static const struct ddr_patch ddr_set_1gb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_1gb_patch),
	DDR_PATCH(DDR_TBL_FSPCFG(0), ddr_fsp0_ddrc_cfg_1gb_patch),
	DDR_PATCH(DDR_TBL_FSPCFG(1), ddr_fsp1_ddrc_cfg_1gb_patch),
	DDR_PATCH(DDR_TBL_FSPCFG(2), ddr_fsp2_ddrc_cfg_1gb_patch),
};

static const struct ddr_patch ddr_set_512mb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_512mb_patch),
	DDR_PATCH(DDR_TBL_FSPCFG(0), ddr_fsp0_ddrc_cfg_512mb_patch),
	DDR_PATCH(DDR_TBL_FSPCFG(1), ddr_fsp1_ddrc_cfg_512mb_patch),
	DDR_PATCH(DDR_TBL_FSPCFG(2), ddr_fsp2_ddrc_cfg_512mb_patch),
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
	case DDR_VARIANT_1GB:
		DDR_APPLY(ddr_set_1gb);
		break;
	case DDR_VARIANT_512MB:
		DDR_APPLY(ddr_set_512mb);
		break;
	default:
		/* 2GB base config, no patches needed */
		break;
	}
}

/* Tried from the largest to the smallest */
static const struct ddr_variant ddr_variants[] = {
	{ DDR_VARIANT_2GB, SZ_2G, 0x18, "2GB" },
	{ DDR_VARIANT_1GB, SZ_1G, 0x10, "1GB" },
	{ DDR_VARIANT_512MB, SZ_512M, 0x08, "512MB" },
};

static const struct ddr_config ddr_config = {
	.timing = &dram_timing,
	.variants = ddr_variants,
	.num = ARRAY_SIZE(ddr_variants),
	.patch = ddr_variant,
	.reset = imx9_ddr_reset,
};

void nitrogen_imx91_dram_init(void)
{
	imx_ddr_init(&ddr_config);
}
