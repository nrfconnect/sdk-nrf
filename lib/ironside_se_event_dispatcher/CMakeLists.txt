#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

zephyr_library()
zephyr_library_sources(ironside_se_event_dispatcher.c)
zephyr_linker_sources(RODATA ironside_se_event_dispatcher.ld)
