/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/* Range of the FICR, UICR and SICR that bl_mpc_mcuboot covers with one read-only region.
 * Only the ones that have a devicetree node (labels ficr, uicr, sicr) are covered, and only if
 * they are contiguous.
 */

#ifndef BL_MPC_MCUBOOT_INFO_H_
#define BL_MPC_MCUBOOT_INFO_H_

#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>

#define BL_MPC_MCUBOOT_NODE_PRESENT(label) DT_NODE_EXISTS(DT_NODELABEL(label))
#define BL_MPC_MCUBOOT_NODE_START(label)                                                           \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(label)), (DT_REG_ADDR(DT_NODELABEL(label))), (0))
#define BL_MPC_MCUBOOT_NODE_END(label)                                                             \
	COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(label)),                                           \
		    (DT_REG_ADDR(DT_NODELABEL(label)) + DT_REG_SIZE(DT_NODELABEL(label))), (0))

#define BL_MPC_MCUBOOT_FICR_PRESENT BL_MPC_MCUBOOT_NODE_PRESENT(ficr)
#define BL_MPC_MCUBOOT_UICR_PRESENT BL_MPC_MCUBOOT_NODE_PRESENT(uicr)
#define BL_MPC_MCUBOOT_SICR_PRESENT BL_MPC_MCUBOOT_NODE_PRESENT(sicr)

/* Start and end (first address after) of each node, 0 if the node is not in the devicetree. */
#define BL_MPC_MCUBOOT_FICR_START BL_MPC_MCUBOOT_NODE_START(ficr)
#define BL_MPC_MCUBOOT_UICR_START BL_MPC_MCUBOOT_NODE_START(uicr)
#define BL_MPC_MCUBOOT_SICR_START BL_MPC_MCUBOOT_NODE_START(sicr)
#define BL_MPC_MCUBOOT_FICR_END   BL_MPC_MCUBOOT_NODE_END(ficr)
#define BL_MPC_MCUBOOT_UICR_END   BL_MPC_MCUBOOT_NODE_END(uicr)
#define BL_MPC_MCUBOOT_SICR_END   BL_MPC_MCUBOOT_NODE_END(sicr)

/* The nodes that exist must form one contiguous range, because one region covers them. The FICR
 * and the SICR without the UICR between them are not contiguous.
 */
#define BL_MPC_MCUBOOT_INFO_CONTIGUOUS                                                             \
	((!BL_MPC_MCUBOOT_FICR_PRESENT || !BL_MPC_MCUBOOT_UICR_PRESENT ||                          \
	  BL_MPC_MCUBOOT_FICR_END == BL_MPC_MCUBOOT_UICR_START) &&                                 \
	 (!BL_MPC_MCUBOOT_UICR_PRESENT || !BL_MPC_MCUBOOT_SICR_PRESENT ||                          \
	  BL_MPC_MCUBOOT_UICR_END == BL_MPC_MCUBOOT_SICR_START) &&                                 \
	 !(BL_MPC_MCUBOOT_FICR_PRESENT && BL_MPC_MCUBOOT_SICR_PRESENT &&                           \
	   !BL_MPC_MCUBOOT_UICR_PRESENT))
#define BL_MPC_MCUBOOT_INFO_ANY                                                                    \
	(BL_MPC_MCUBOOT_FICR_PRESENT || BL_MPC_MCUBOOT_UICR_PRESENT || BL_MPC_MCUBOOT_SICR_PRESENT)

/* 1 if the read-only FICR, UICR and SICR region is added, otherwise 0. */
#define BL_MPC_MCUBOOT_INFO_PRESENT (BL_MPC_MCUBOOT_INFO_ANY && BL_MPC_MCUBOOT_INFO_CONTIGUOUS)

/* Start and end (first address after) of the region, 0 if there is none. */
#define BL_MPC_MCUBOOT_INFO_START                                                                  \
	(!BL_MPC_MCUBOOT_INFO_PRESENT                                                              \
		 ? 0                                                                               \
		 : (BL_MPC_MCUBOOT_FICR_PRESENT                                                    \
			    ? BL_MPC_MCUBOOT_FICR_START                                            \
			    : (BL_MPC_MCUBOOT_UICR_PRESENT ? BL_MPC_MCUBOOT_UICR_START             \
							   : BL_MPC_MCUBOOT_SICR_START)))
#define BL_MPC_MCUBOOT_INFO_END                                                                    \
	(!BL_MPC_MCUBOOT_INFO_PRESENT                                                              \
		 ? 0                                                                               \
		 : (BL_MPC_MCUBOOT_SICR_PRESENT                                                    \
			    ? BL_MPC_MCUBOOT_SICR_END                                              \
			    : (BL_MPC_MCUBOOT_UICR_PRESENT ? BL_MPC_MCUBOOT_UICR_END               \
							   : BL_MPC_MCUBOOT_FICR_END)))

#endif /* BL_MPC_MCUBOOT_INFO_H_ */
