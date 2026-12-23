#
# Copyright (c) 2024 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

find_package(Python3 REQUIRED)

function(mesh_dfu_metadata)
  set(metadata_dir ${CMAKE_BINARY_DIR}/${DEFAULT_IMAGE}/zephyr)
  set(metadata_depends ${CMAKE_BINARY_DIR}/dfu_application.zip)

  add_custom_command(
    OUTPUT ${metadata_dir}/dfu_application.zip_ble_mesh_metadata.json
    COMMAND
    ${PYTHON_EXECUTABLE}
    ${ZEPHYR_NRF_MODULE_DIR}/scripts/bluetooth/mesh/mesh_dfu_metadata.py
    --bin-path ${metadata_dir}
    DEPENDS ${metadata_depends}
  )

  add_custom_target(
    parse_mesh_metadata
    ALL
    DEPENDS ${metadata_dir}/dfu_application.zip_ble_mesh_metadata.json
  )

  add_custom_target(
    # Prints the metadata, generating it first if needed.
    ble_mesh_dfu_metadata
    COMMAND
    ${PYTHON_EXECUTABLE}
    ${ZEPHYR_NRF_MODULE_DIR}/scripts/bluetooth/mesh/mesh_dfu_metadata.py
    --bin-path ${metadata_dir}
    --print-metadata
    COMMAND_EXPAND_LISTS
    COMMENT "Printing Bluetooth Mesh DFU metadata..."
  )

  # The metadata must be generated before it can be printed.
  add_dependencies(ble_mesh_dfu_metadata parse_mesh_metadata)
endfunction()

mesh_dfu_metadata()
