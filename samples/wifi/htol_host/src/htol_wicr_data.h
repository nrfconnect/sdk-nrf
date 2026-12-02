/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#ifndef HTOL_WICR_DATA_H__
#define HTOL_WICR_DATA_H__

/** WICR NVR image — matches default nRF7120 WICR layout (not HTOL shared mem). */

#define HTOL_WICR_LMAC_INIT_PC         0x28080000U
#define HTOL_WICR_UMAC_INIT_PC         0x28180000U
#define HTOL_WICR_LMAC_ROM_PATCH_ADDR  0x001f07b0U
#define HTOL_WICR_UMAC_ROM_PATCH_ADDR  0x001f78e0U

#define HTOL_WICR_COMMAND_MBOX_ADDR    0x200c0000U
#define HTOL_WICR_COMMAND_MBOX_SIZE    0x00000800U
#define HTOL_WICR_EVENT_MBOX_ADDR      0x200c0800U
#define HTOL_WICR_EVENT_MBOX_SIZE      0x00000800U
#define HTOL_WICR_SPARE_MBOX_ADDR      0x200c1000U
#define HTOL_WICR_SPARE_MBOX_SIZE      0x00004000U

#define HTOL_WICR_VTF_DATA_ADDR        0x200fdfe0U

#endif /* HTOL_WICR_DATA_H__ */