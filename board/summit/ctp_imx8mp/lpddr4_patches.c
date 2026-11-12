// SPDX-License-Identifier: GPL-2.0+
/*
 * DRAM setup of the Common Test Platform i.MX8MP, it has a single 4GB variant.
 */

#include <linux/sizes.h>
#include <linux/errno.h>
#include <asm/global_data.h>
#include "../common/imx-common.h"

DECLARE_GLOBAL_DATA_PTR;

/* Same encoding of the memory fuse (bank 14, word 0) as the Summit SOM */
#define DDR_VARIANT_4GB		3

#if defined(CONFIG_XPL_BUILD)

extern struct dram_timing_info dram_timing;

/* The timing tables are the 4GB ones, nothing to patch */
static void ddr_variant(u32 id, bool apply)
{
}

static const struct ddr_variant ddr_variants[] = {
	{ DDR_VARIANT_4GB, SZ_4G, 0x10, "4GB" },
};

static const struct ddr_config ddr_config = {
	.timing = &dram_timing,
	.variants = ddr_variants,
	.num = ARRAY_SIZE(ddr_variants),
	.fuse_bank = 14,
	.fuse_word = 0,
	.patch = ddr_variant,
};

void ctp_imx8mp_dram_init(void)
{
	imx_ddr_init(&ddr_config);
}

#endif /* CONFIG_XPL_BUILD */

/*
 * SPL: the size set by the DRAM init above goes to gd->ram_size, the generic
 * SPL_ATF code then fills the memory node of the device tree from gd->dram[].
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
