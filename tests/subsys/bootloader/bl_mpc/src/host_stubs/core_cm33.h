/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

/* Minimal replacement for the CMSIS Cortex-M33 core header on a host build. */

#ifndef HOST_STUBS_CORE_CM33_H_
#define HOST_STUBS_CORE_CM33_H_

#define __I   volatile const
#define __O   volatile
#define __IO  volatile
#define __IM  volatile const
#define __OM  volatile
#define __IOM volatile

#define __DSB()
#define __ISB()

#endif /* HOST_STUBS_CORE_CM33_H_ */
