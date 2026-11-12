// SPDX-License-Identifier: GPL-2.0+
/*
 * DDR patching helpers for Summit SOM i.MX8MP.
 *
 * These patches apply size-specific updates on top of the 4GB DDR tables.
 */

#include <linux/sizes.h>
#include <linux/errno.h>
#include <asm/global_data.h>
#include "../common/imx-common.h"

DECLARE_GLOBAL_DATA_PTR;

/* Values of the memory fuse, bank 14 word 0 */
enum summitsom_imx8mp_ddr_patch_control {
	DDR_PATCH_1GB = 1,
	DDR_PATCH_2GB = 2,
	DDR_PATCH_4GB = 3,
	DDR_PATCH_512MB = 4,
	DDR_PATCH_2GB_R2 = 5,
};

#define MEMORY_FUSE_BANK 14
#define MEMORY_FUSE_WORD 0

#if defined(CONFIG_XPL_BUILD)

extern struct dram_timing_info dram_timing;

/* ============================================================================
 * 2GB Configuration Patches (MT53D512M32D2-046 IT:A)
 * ============================================================================ */

static struct dram_cfg_param ddr_ddrc_cfg_2gb_patch[] = {
	{0x3d400000, 0xa1080020},  /* MSTR: 2GB density configuration */
	{0x3d400200, 0x1f},        /* ADDRMAP0: Different address mapping */
};

static struct dram_cfg_param ddr_fsp_common_2gb_patch[] = {
	{0x54012, 0x110},  /* PHYCALMode: 2GB CS configuration */
	{0x5402c, 0x1},    /* DRAMFreq: Adjusted for 2GB */
};

/* ============================================================================
 * 1GB Configuration Patches (MT53E256M32D2-046 IT:B)
 * ============================================================================ */

static struct dram_cfg_param ddr_ddrc_cfg_1gb_patch[] = {
	{0x3d400000, 0xa1080020},  /* MSTR: 1GB density configuration */
	{0x3d400064, 0x7a00b4},    /* RFSHTMG: Refresh timing for 1GB */
	{0x3d400138, 0xbc},        /* ZQCTL0: ZQ calibration timing */
	{0x3d400200, 0x1f},        /* ADDRMAP0: Address mapping */
	{0x3d400218, 0xf070707},   /* ADDRMAP6: Bank/row address mapping */
	{0x3d402064, 0xc0012},     /* PERF Read CAM */
	{0x3d402138, 0x13},        /* DFITMG1: DFI timing */
	{0x3d403064, 0x30005},     /* PERF Read CAM */
	{0x3d403138, 0x5},         /* DFITMG1: DFI timing */
};

static struct dram_cfg_param ddr_fsp_common_1gb_patch[] = {
	{0x54012, 0x110},  /* PHYCALMode: 1GB CS configuration */
	{0x5402c, 0x1},    /* DRAMFreq: Adjusted for 1GB */
};

/* ============================================================================
 * 512MB Configuration Patches (MT53E128M32D2-053 IT:B)
 * NOTE: This configuration runs at 3600MHz instead of 4000MHz
 * ============================================================================ */

static struct dram_cfg_param ddr_ddrc_cfg_512mb_patch[] = {
	{0x3d400000, 0xa1080020},    /* MSTR: 512MB density configuration */
	{0x3d400024, 0x1b77400},     /* RFSHCTL3: Refresh control */
	{0x3d400064, 0x6d0075},      /* RFSHTMG: Refresh timing for 512MB @ 3600MHz */
	{0x3d4000d0, 0xc00306df},    /* INIT0: Initialization timing */
	{0x3d4000d4, 0xb10000},      /* INIT1: Initialization timing */
	{0x3d4000dc, 0xe40036},      /* INIT3: MR0/MR1 programming */
	{0x3d400100, 0x1d241e26},    /* DRAMTMG0: tRAS/tRCD/tRP timing */
	{0x3d400104, 0x70739},       /* DRAMTMG1: tRC/tRFC timing */
	{0x3d40010c, 0xd0d000},      /* DRAMTMG3: tMOD/tMRD timing */
	{0x3d400110, 0x11040911},    /* DRAMTMG4: tRRD/tCCD/tRTP timing */
	{0x3d400114, 0x2050e0e},     /* DRAMTMG5: tCKE/tCKESR timing */
	{0x3d400118, 0x1010008},     /* DRAMTMG8: Post-mpc/mpr timing */
	{0x3d400130, 0x20700},       /* ODTCFG: ODT configuration */
	{0x3d400134, 0xd100002},     /* ODTMAP: ODT mapping */
	{0x3d400138, 0x7c},          /* ZQCTL0: ZQ calibration timing */
	{0x3d400144, 0xb4005a},      /* ZQCTL1: ZQ calibration values */
	{0x3d400180, 0x384001b},     /* DFIUPD0: DFI update timing */
	{0x3d400184, 0x2d06ddd},     /* DFIUPD1: DFI update timing */
	{0x3d400190, 0x49b820c},     /* DFIMISC: DFI misc settings */
	{0x3d4001b4, 0x1b0c},        /* DFISTAT: DFI status */
	{0x3d400108, 0x810191a},     /* DRAMTMG2: Read/write timing */
	{0x3d400200, 0x1f},          /* ADDRMAP0: Address mapping */
	{0x3d400218, 0xf0f0707},     /* ADDRMAP6: Bank/row address mapping */
	{0x3d402064, 0xc000d},       /* PERF Read CAM */
	{0x3d402138, 0xe},           /* DFITMG1: DFI timing */
	{0x3d403064, 0x30004},       /* PERF Read CAM */
	{0x3d403138, 0x4},           /* DFITMG1: DFI timing */
};

static struct dram_cfg_param ddr_ddrphy_cfg_512mb_patch[] = {
	{0x200c5, 0x19},   /* Master DLL override value */
	{0x20008, 0x384},  /* Calibration segment */
};

static struct dram_cfg_param ddr_phy_pie_512mb_patch[] = {
	{0x2000b, 0x3f5},  /* PIE timing parameter 1 */
	{0x2000c, 0xe1},   /* PIE timing parameter 2 */
	{0x2000d, 0x8ca},  /* PIE timing parameter 3 */
};

static struct dram_cfg_param ddr_fsp_common_512mb_patch[] = {
	{0x54003, 0xe10},    /* DFI frequency: 3600MHz (vs 4000MHz) */
	{0x54012, 0x110},    /* PHYCALMode: 512MB CS configuration */
	{0x54019, 0x36e4},   /* MR1/MR2 values for 3600MHz */
	{0x5401f, 0x36e4},   /* MR1/MR2 values for 3600MHz */
	{0x5402c, 0x1},      /* DRAMFreq: Adjusted for 512MB */
	{0x54032, 0xe400},   /* Message block parameters */
	{0x54033, 0x3336},   /* Message block parameters */
	{0x54038, 0xe400},   /* Message block parameters */
	{0x54039, 0x3336},   /* Message block parameters */
};

/*
 * The 4GB base tables are patched for the other variants. The patches of the
 * FSP tables go to all of them, as they always did.
 */
static const struct ddr_patch ddr_set_2gb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_2gb_patch),
	DDR_PATCH(DDR_TBL_FSP_ALL, ddr_fsp_common_2gb_patch),
};

static const struct ddr_patch ddr_set_1gb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_1gb_patch),
	DDR_PATCH(DDR_TBL_FSP_ALL, ddr_fsp_common_1gb_patch),
};

static const struct ddr_patch ddr_set_512mb[] = {
	DDR_PATCH(DDR_TBL_DDRC, ddr_ddrc_cfg_512mb_patch),
	DDR_PATCH(DDR_TBL_PHY, ddr_ddrphy_cfg_512mb_patch),
	DDR_PATCH(DDR_TBL_PIE, ddr_phy_pie_512mb_patch),
	DDR_PATCH(DDR_TBL_FSP_ALL, ddr_fsp_common_512mb_patch),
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
	case DDR_PATCH_2GB:
	case DDR_PATCH_2GB_R2:
		DDR_APPLY(ddr_set_2gb);
		break;
	case DDR_PATCH_1GB:
		DDR_APPLY(ddr_set_1gb);
		break;
	case DDR_PATCH_512MB:
		DDR_APPLY(ddr_set_512mb);
		break;
	default:
		/* 4GB base config, no patches needed */
		break;
	}
}

/*
 * Tried from the largest to the smallest, the smallest is used when nothing
 * matches. The mr8 is the LPDDR4 MR8 density of the part, the type bits are
 * ignored as the parts of the variants differ in them.
 */
static const struct ddr_variant ddr_variants[] = {
	{ DDR_PATCH_4GB, SZ_4G, 0x10, "4GB" },
	{ DDR_PATCH_2GB, SZ_2G, 0x10, "2GB" },
	{ DDR_PATCH_1GB, SZ_1G, 0x08, "1GB" },
	{ DDR_PATCH_512MB, SZ_512M, 0x00, "512MB" },
};

/* Same timing as 2GB, cannot be told from it, config or fuse only */
static const struct ddr_variant ddr_manual[] = {
	{ DDR_PATCH_2GB_R2, SZ_2G, 0, "2GB R2" },
};

static const struct ddr_config ddr_config = {
	.timing = &dram_timing,
	.variants = ddr_variants,
	.num = ARRAY_SIZE(ddr_variants),
	.manual = ddr_manual,
	.num_manual = ARRAY_SIZE(ddr_manual),
	.fuse_bank = MEMORY_FUSE_BANK,
	.fuse_word = MEMORY_FUSE_WORD,
	.patch = ddr_variant,
};

void summitsom_imx8mp_dram_init(void)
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
