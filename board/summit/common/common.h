#ifndef _BOARD_SUMMIT_COMMON_H
#define _BOARD_SUMMIT_COMMON_H

void set_bootside(void);
void set_serial_number(void);
void summit_hab_lifecycle_init(void);

#if IS_ENABLED(CONFIG_SUMMIT_IMX8M_NDM)
void summit_imx8m_ndm_fixup(void *fdt);
#else
static inline void summit_imx8m_ndm_fixup(void *fdt) { }
#endif

#endif /* _BOARD_SUMMIT_COMMON_H */
