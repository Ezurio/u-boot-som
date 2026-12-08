// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2026 Ezurio LLC
 */

#include <init.h>
#include <env.h>
#include <fdt_support.h>
#include <linux/libfdt.h>
#include <i2c.h>
#include <dm/uclass.h>

#include "../common/common.h"

int board_late_init(void)
{
	if (IS_ENABLED(CONFIG_ENV_VARS_UBOOT_RUNTIME_CONFIG)) {
		env_set("board_name", "Nitrogen");
		env_set("board_rev", "iMX8MM");
	}

	set_serial_number();
	set_bootside();
	if (IS_ENABLED(CONFIG_SUMMIT_AUTO_CLOSE))
		summit_hab_lifecycle_init();

	return 0;
}

#ifdef CONFIG_OF_BOARD_SETUP
int ft_adjust_for_smarc_rev2(void *blob)
{
	struct udevice *bus, *dev;
	const char *name;
	int node, ret;

	/* Try to probe rv3028 on I2C to see if it's physically present */
	ret = uclass_get_device_by_seq(UCLASS_I2C, 0, &bus);
	if (ret) {
		debug("%s: Can't find I2C bus 0\n", __func__);
		return 0;
	}

	/* Probe rv3028 at address 0x52 */
	ret = dm_i2c_probe(bus, 0x52, 0, &dev);
	if (ret == 0) {
		/* rv3028 is present on I2C, no action needed */
		debug("%s: rv3028 detected on I2C\n", __func__);
		return 0;
	}

	/* Find rv3028 node with compatible string and name rv3028@52 */
	fdt_for_each_node_by_compatible(node, blob, node,
					"microcrystal,rv3028") {
		/* Check if this node has the name rv3028@52 */
		name = fdt_get_name(blob, node, NULL);
		if (name && strcmp(name, "rv3028@52") == 0) {
			/* Found the correct node */
			break;
		}
	}

	if (node < 0) {
		/* rv3028@52 not found, no action needed */
		return 0;
	}

	/* Disable rv3028 node */
	fdt_status_disabled(blob, node);

	/* Find the reg_slow_clock node */
	node = fdt_path_offset(blob, "/regulator-slow-clock");
	if (node >= 0) {
		/* Set compatible property to regulator-fixed */
		fdt_setprop_string(blob, node, "compatible", "regulator-fixed");
		fdt_setprop_string(blob, node, "pinctrl-names", "default");
	} else {
		debug("Warning: regulator-slow-clock node not found\n");
	}

	/* Get aliases node once for all alias operations */
	int aliases_node = fdt_path_offset(blob, "/aliases");
	if (aliases_node < 0) {
		debug("Warning: /aliases node not found\n");
		return 0;
	}

	/* Get phandle from rtc1 alias and assign it to rtc0 */
	const fdt32_t *rtc1_prop = fdt_getprop(blob, aliases_node, "rtc1",
						NULL);
	if (rtc1_prop) {
		u32 rtc1_phandle = fdt32_to_cpu(*rtc1_prop);
		/* Set rtc0 alias to the same phandle as rtc1 */
		fdt_setprop_u32(blob, aliases_node, "rtc0", rtc1_phandle);
	}

	/* Get phandle from rtc2 alias and assign it to rtc1 */
	const fdt32_t *rtc2_prop = fdt_getprop(blob, aliases_node, "rtc2",
						NULL);
	if (rtc2_prop) {
		u32 rtc2_phandle = fdt32_to_cpu(*rtc2_prop);
		/* Set rtc1 alias to the same phandle as rtc2 */
		fdt_setprop_u32(blob, aliases_node, "rtc1", rtc2_phandle);
	}

	/* Delete rtc2 alias */
	fdt_delprop(blob, aliases_node, "rtc2");

	return 0;
}

/* Clock ID of dt-bindings/clock/imx8mm-clock.h */
#define IMX8MM_SYS_PLL1_800M	56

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

/*
 * The DT has the overdrive clocks, lower the ones the nominal mode can't run.
 * The driver of the DDRC checks the OPPs against the frequencies of BL31,
 * the DRAM clock is a quarter of the 2000 MT/s of the nominal DDR tables.
 */
static void ft_fixup_nominal_opp(void *blob)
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

	/* The CPU can't go above 1.2GHz (0.85V) with the nominal rails */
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

int ft_board_setup(void *blob, struct bd_info *bd)
{
	int ret;

	if (IS_ENABLED(CONFIG_NITROGEN_IMX8MM_NOMINAL))
		ft_fixup_nominal_opp(blob);

	/* Check if board compatible is summit,imx8mm-nitrogen-smarc */
	ret = fdt_node_check_compatible(blob, 0,
					 "summit,imx8mm-nitrogen-smarc");
	if (ret == 0)
		return ft_adjust_for_smarc_rev2(blob);

	return 0;
}
#endif
