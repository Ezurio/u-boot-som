#
# Copyright 2026 Ezurio LLC
#
# SPDX-License-Identifier:      GPL-2.0+
#

obj-y += nitrogen_imx8mm.o 
obj-y += lpddr4_patches.o 
obj-y += ../common/imx-common.o

ifdef CONFIG_XPL_BUILD
obj-$(CONFIG_XPL_BUILD) += spl.o 
ifdef CONFIG_NITROGEN_IMX8MM_NOMINAL
obj-$(CONFIG_XPL_BUILD) += lpddr4_timing_nom.o
else
obj-$(CONFIG_XPL_BUILD) += lpddr4_timing.o
endif
else
obj-$(CONFIG_SUMMIT_AUTO_CLOSE) += ../common/hab4-lifecycle.o
endif
