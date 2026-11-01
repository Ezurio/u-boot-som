// SPDX-License-Identifier: GPL-2.0
/* Summit Tungsten MT83XX board support. */

#include <dm.h>
#include <env.h>
#include <cpu_func.h>
#include <fastboot.h>
#include <g_dnl.h>
#include <init.h>
#include <misc.h>
#include <net-common.h>
#include <nvmem.h>
#include <spl.h>
#include <asm/cache.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <linux/sizes.h>

#include "../common/common.h"

/* The serial number is the base MAC address stored in the e-fuse. */
#if CONFIG_IS_ENABLED(MTK_EFUSE) && CONFIG_IS_ENABLED(NVMEM)
void set_serial_number(void)
{
	struct udevice *dev;
	struct nvmem_cell cell;
	u8 mac[ETH_ALEN];
	char serial[2 * ETH_ALEN + 1];
	int ret;

#ifndef CONFIG_XPL_BUILD
	if (env_get("serial#"))
		return;
#endif

	ret = uclass_get_device_by_driver(UCLASS_MISC, DM_DRIVER_GET(mtk_efuse),
					  &dev);
	if (ret) {
		pr_err("Cannot find e-fuse: %d\n", ret);
		return;
	}

	ret = nvmem_cell_get_by_name(dev, "mac-address", &cell);
	if (!ret)
		ret = nvmem_cell_read(&cell, mac, sizeof(mac));
	if (ret || !is_valid_ethaddr(mac)) {
		pr_err("e-fuse MAC not available, can't set serial\n");
		return;
	}

	snprintf(serial, sizeof(serial), "%02x%02x%02x%02x%02x%02x",
		 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
#ifdef CONFIG_XPL_BUILD
	/* SPL has no environment; the fastboot USB gadget takes the serial directly. */
	g_dnl_set_serialnumber(serial);
#else
	env_set("serial#", serial);
#endif
}
#else
void set_serial_number(void)
{
}
#endif

#if defined(CONFIG_SUMMIT_TUNGSTEN_MT83XX_UBOOT_RAM_DA) && \
	defined(CONFIG_XPL_BUILD)
DECLARE_GLOBAL_DATA_PTR;

u32 mtk_board_boot_device(u32 boot_dev)
{
	return BOOT_DEVICE_RAM;
}

void spl_board_init(void)
{
	/* Same flow as U-Boot proper: reserve the TLB at the top of RAM, then enable caches. */
	dram_init();
	gd->ram_top = gd->ram_base + gd->ram_size;
	gd->relocaddr = board_get_usable_ram_top(0);
	arm_reserve_mmu();
	enable_caches();

	set_serial_number();

	/* Download straight to the FIT load address that SPL boots from. */
	if (fastboot_usb_run(0, (void *)CONFIG_SPL_LOAD_FIT_ADDRESS, SZ_4M))
		pr_err("Fastboot failed\n");
}
#endif

int board_init(void)
{
	struct udevice *dev;
	int ret;

	if (CONFIG_IS_ENABLED(USB_GADGET)) {
		ret = uclass_get_device(UCLASS_USB_GADGET_GENERIC, 0, &dev);
		if (ret) {
			pr_err("%s: Cannot find USB device\n", __func__);
			return ret;
		}
	}

	/* Enable the SCP SRAM used by the Genio platform. */
	for (u32 val = 0xffffffff; val != 0; ) {
		val >>= 1;
		writel(val, 0x1072102c);
	}

	return 0;
}

int board_late_init(void)
{
#if defined(CONFIG_ENV_VARS_UBOOT_RUNTIME_CONFIG)
	env_set("board_name", "Tungsten MT83XX");
	env_set("board_rev",
		ofnode_device_is_compatible(ofnode_root(), "mediatek,mt8370") ?
		"MT8370" : "MT8390");
#endif

	set_serial_number();
	set_bootside();

	return 0;
}