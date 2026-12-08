// SPDX-License-Identifier: GPL-2.0+
/*
 * i.MX8MM nominal drive mode (NDM): update the kernel DT for the 0.85V rails
 *
 * The kernel DT has the overdrive clocks and CPU OPPs. The NDM rails can't run
 * them, so lower them to the NDM limits.
 *
 * Copyright 2025 Ezurio LLC
 */

#include <fdt_support.h>
#include <linux/libfdt.h>
#include <linux/kernel.h>

#include "common.h"

/* Replace a cell of a property of the DT in place */
static void ft_set_cell(void *blob, const char *path, const char *prop,
			int cell, u32 val)
{
	int node = fdt_path_offset(blob, path);
	fdt32_t *p;
	int len;

	if (node < 0)
		return;

	p = fdt_getprop_w(blob, node, prop, &len);
	if (p && len >= (cell + 1) * (int)sizeof(*p))
		p[cell] = cpu_to_fdt32(val);
}

/* Clock ID of dt-bindings/clock/imx8mm-clock.h */
#define IMX8MM_SYS_PLL1_800M	56

/*
 * The driver of the DDRC checks the OPPs against the frequencies of BL31,
 * the DRAM clock is a quarter of the 2000 MT/s of the NDM DDR tables.
 */
static void imx8mm_ndm_fixup(void *blob)
{
	static const char * const cpu_opps[] = {
		"/opp-table/opp-1600000000",
		"/opp-table/opp-1800000000",
	};
	int i, opp;

	opp = fdt_path_offset(blob, "/soc@0/memory-controller@3d400000/opp-table/opp-750000000");
	if (opp >= 0) {
		fdt_set_name(blob, opp, "opp-500000000");
		fdt_setprop_u64(blob, opp, "opp-hz", 500000000);
	}

	/* The CPU can't go above 1.2GHz (0.85V) with the NDM rails */
	for (i = 0; i < ARRAY_SIZE(cpu_opps); i++) {
		opp = fdt_path_offset(blob, cpu_opps[i]);
		if (opp >= 0)
			fdt_del_node(blob, opp);
	}

	/* The GPU is 800MHz (1GHz in overdrive), 3D and 2D share the PLL */
	ft_set_cell(blob, "/soc@0/gpu@38000000", "assigned-clock-rates", 1, 800000000);
	ft_set_cell(blob, "/soc@0/gpu@38008000", "assigned-clock-rates", 1, 800000000);

	/*
	 * The G1, G2 and H1 of the VPU are 450MHz max (600MHz in overdrive).
	 * The DT doesn't set the VPU PLL, use the 800MHz system PLL / 2.
	 */
	ft_set_cell(blob, "/soc@0/blk-ctrl@38330000", "assigned-clock-parents", 1, IMX8MM_SYS_PLL1_800M);
	ft_set_cell(blob, "/soc@0/blk-ctrl@38330000", "assigned-clock-parents", 3, IMX8MM_SYS_PLL1_800M);
	ft_set_cell(blob, "/soc@0/blk-ctrl@38330000", "assigned-clock-rates", 0, 400000000);
	ft_set_cell(blob, "/soc@0/blk-ctrl@38330000", "assigned-clock-rates", 1, 400000000);
	ft_set_cell(blob, "/soc@0/video-codec@38320000", "assigned-clock-parents", 1, IMX8MM_SYS_PLL1_800M);
	ft_set_cell(blob, "/soc@0/video-codec@38320000", "assigned-clock-rates", 0, 400000000);
}

void summit_imx8m_ndm_fixup(void *blob)
{
	imx8mm_ndm_fixup(blob);
}
