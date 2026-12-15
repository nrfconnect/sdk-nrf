"""
Copyright (c) 2022 Nordic Semiconductor
SPDX-License-Identifier: Apache-2.0

This module contains per-docset variables with a list of tuples
(old_url, newest_url) for pages that need a redirect. This list allows redirecting
old URLs (caused by, for example, reorganizing doc directories).

Notes:
    - Keep URLs relative to document root (NO leading slash and
      without the html extension).
    - Keep URLs in the order of pages from the doc hierarchy. Move entry order if hierarchy changes.
    - Comments mention the page name; edit the comment when the page name changes.
    - Each comment is valid for the line where it is added AND all lines without comment after it.
    - If a page was removed, mention in the comment when it was removed, if possible.
      A redirect should still point to another page.

Examples:
    ("old/README", "absolutely/newer/index"), # Name of the page
    ("new/index", "absolutely/newer/index"),
    ("even/newer/index", "absolutely/newer/index"),
"""

NRF = (
    # Directory-style URL redirects for toctree landing pages without index.rst
    ("app_dev/board_names/index", "app_dev/board_names"),
    ("app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib/index", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib"),
    ("app_dev/device_guides/coprocessors/hpf/index", "app_dev/device_guides/coprocessors/hpf"),
    ("app_dev/device_guides/fem/fem_software_support/index", "app_dev/device_guides/fem/fem_software_support"),
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_architecture/index", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture"),
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_ironside/index", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"),
    ("app_dev/index", "app_dev"),
    ("applications/index", "applications"),
    ("dev_model_and_contributions/documentation/templates/index", "dev_model_and_contributions/documentation/templates"),
    ("dev_model_and_contributions/documentation/index", "dev_model_and_contributions/documentation"),
    ("dev_model_and_contributions/index", "dev_model_and_contributions"),
    ("drivers/wifi/index", "drivers/wifi"),
    ("drivers/index", "drivers"),
    ("installation/index", "installation"),
    ("integrations/index", "integrations"),
    ("libraries/bluetooth/mesh/gen_battery/index", "libraries/bluetooth/mesh/gen_battery"),
    ("libraries/bluetooth/mesh/gen_dtt/index", "libraries/bluetooth/mesh/gen_dtt"),
    ("libraries/bluetooth/mesh/gen_loc/index", "libraries/bluetooth/mesh/gen_loc"),
    ("libraries/bluetooth/mesh/gen_lvl/index", "libraries/bluetooth/mesh/gen_lvl"),
    ("libraries/bluetooth/mesh/gen_onoff/index", "libraries/bluetooth/mesh/gen_onoff"),
    ("libraries/bluetooth/mesh/gen_plvl/index", "libraries/bluetooth/mesh/gen_plvl"),
    ("libraries/bluetooth/mesh/gen_ponoff/index", "libraries/bluetooth/mesh/gen_ponoff"),
    ("libraries/bluetooth/mesh/gen_prop/index", "libraries/bluetooth/mesh/gen_prop"),
    ("libraries/bluetooth/mesh/light_ctl/index", "libraries/bluetooth/mesh/light_ctl"),
    ("libraries/bluetooth/mesh/light_ctrl/index", "libraries/bluetooth/mesh/light_ctrl"),
    ("libraries/bluetooth/mesh/light_hsl/index", "libraries/bluetooth/mesh/light_hsl"),
    ("libraries/bluetooth/mesh/light_xyl/index", "libraries/bluetooth/mesh/light_xyl"),
    ("libraries/bluetooth/mesh/lightness/index", "libraries/bluetooth/mesh/lightness"),
    ("libraries/bluetooth/mesh/models/index", "libraries/bluetooth/mesh/models"),
    ("libraries/bluetooth/mesh/scene/index", "libraries/bluetooth/mesh/scene"),
    ("libraries/bluetooth/mesh/scheduler/index", "libraries/bluetooth/mesh/scheduler"),
    ("libraries/bluetooth/mesh/sensor_models/index", "libraries/bluetooth/mesh/sensor_models"),
    ("libraries/bluetooth/mesh/time/index", "libraries/bluetooth/mesh/time"),
    ("libraries/bluetooth/mesh/index", "libraries/bluetooth/mesh"),
    ("protocols/bt/bt_mesh/fota/index", "protocols/bt/bt_mesh/fota"),
    ("protocols/index", "protocols"),
    ("releases_and_maturity/migration/migration_guide_2.4.99-cs3_to_2.6.99-cs2/index", "releases_and_maturity/migration/migration_guide_2.4.99-cs3_to_2.6.99-cs2"),
    ("releases_and_maturity/migration/migration_guide_nRF54H20_cs_to_2_7/index", "releases_and_maturity/migration/migration_guide_nRF54H20_cs_to_2_7"),
    ("releases_and_maturity/migration_guides/index", "releases_and_maturity/migration_guides"),
    ("releases_and_maturity/ncs_release_model/index", "releases_and_maturity/ncs_release_model"),
    ("releases_and_maturity/release_notes/index", "releases_and_maturity/release_notes"),
    ("releases_and_maturity/index", "releases_and_maturity"),
    ("samples/bl/index", "samples/bl"),
    ("samples/cellular/index", "samples/cellular"),
    ("samples/crypto/index", "samples/crypto"),
    ("samples/debug/index", "samples/debug"),
    ("samples/dect/index", "samples/dect"),
    ("samples/dfu/index", "samples/dfu"),
    ("samples/esb/index", "samples/esb"),
    ("samples/fast_pair/index", "samples/fast_pair"),
    ("samples/gazell/index", "samples/gazell"),
    ("samples/ironside_se/index", "samples/ironside_se"),
    ("samples/keys/index", "samples/keys"),
    ("samples/mesh/index", "samples/mesh"),
    ("samples/net/index", "samples/net"),
    ("samples/nfc/index", "samples/nfc"),
    ("samples/nrf5340/index", "samples/nrf5340"),
    ("samples/nrf93m1dk/index", "samples/nrf93m1dk"),
    ("samples/openthread/openthread_snippets/index", "samples/openthread/openthread_snippets"),
    ("samples/other/index", "samples/other"),
    ("samples/peripheral/index", "samples/peripheral"),
    ("samples/pmic/index", "samples/pmic"),
    ("samples/sensor/index", "samples/sensor"),
    ("samples/serialization/index", "samples/serialization"),
    ("samples/tfm/index", "samples/tfm"),
    ("samples/thread/index", "samples/thread"),
    ("samples/wifi/index", "samples/wifi"),
    ("samples/wifi_provisioning/index", "samples/wifi_provisioning"),
    ("samples/wifi_radiotest/index", "samples/wifi_radiotest"),
    ("samples/index", "samples"),
    ("scripts/index", "scripts"),
    ("security/index", "security"),
    ("templates/mesh_model_main_README/index", "templates/mesh_model_main_README"),
    ("test_and_optimize/optimizing/power/index", "test_and_optimize/optimizing/power"),
    ("test_and_optimize/index", "test_and_optimize"),
    ("introduction", "index"), # Introduction
    ("ug_nrf9160_gs", "gsg_guides"), # Getting started with nRF9160 DK (removed in v3.0.0)
    ("working_with_nrf/nrf91/nrf9160_gs", "gsg_guides"),
    ("device_guides/working_with_nrf/nrf91/nrf9160_gs", "gsg_guides"),
    ("gsg_guides/nrf9160_gs", "gsg_guides"),
    ("ug_thingy91_gsg", "gsg_guides"), # Getting started with Thingy:91 (removed in v3.0.0)
    ("working_with_nrf/nrf91/thingy91_gsg", "gsg_guides"),
    ("device_guides/working_with_nrf/nrf91/thingy91_gsg", "gsg_guides"),
    ("gsg_guides/thingy91_gsg", "gsg_guides"),
    ("ug_nrf7002_gs", "gsg_guides"), # Getting started with nRF7002 DK (removed in v3.1.0)
    ("working_with_nrf/nrf70/gs", "gsg_guides"),
    ("device_guides/working_with_nrf/nrf70/gs", "gsg_guides"),
    ("gsg_guides/nrf7002_gs", "gsg_guides"),
    ("device_guides/working_with_nrf/nrf53/nrf5340_gs", "gsg_guides"), # Getting started with nRF5340 DK (removed in v2.8.0)
    ("gsg_guides/nrf5340_gs", "gsg_guides"),
    ("gsg_other", "gsg_guides"), # Getting started with other DKs (removed in v3.1.0)
    ("ug_thingy53_gs", "app_dev/device_guides/thingy53/thingy53_precompiled"), # Getting started with Thingy:53 (removed in v3.0.0)
    ("working_with_nrf/nrf53/thingy53_gs", "app_dev/device_guides/thingy53/thingy53_precompiled"),
    ("device_guides/working_with_nrf/nrf53/thingy53_gs", "app_dev/device_guides/thingy53/thingy53_precompiled"),
    ("gsg_guides/thingy53_gs", "app_dev/device_guides/thingy53/thingy53_precompiled"),
    ("ug_nrf52_gs", "gsg_guides"), # Getting started with nRF52 Series (removed in v2.8.0)
    ("working_with_nrf/nrf52/gs", "gsg_guides"),
    ("device_guides/working_with_nrf/nrf52/gs", "gsg_guides"),
    ("gsg_guides/nrf52_gs", "gsg_guides"),
    ("gs_assistant", "installation/install_ncs"), # Installing the nRF Connect SDK
    ("getting_started", "installation"),
    ("getting_started/assistant", "installation/install_ncs"),
    ("installation/assistant", "installation/install_ncs"),
    ("gs_installing", "installation/install_ncs"),
    ("getting_started/installing", "installation/install_ncs"),
    ("installation/installing", "installation/install_ncs"),
    ("gs_updating", "installation/updating"), # Updating repositories and tools
    ("getting_started/updating", "installation/updating"),
    ("gs_recommended_versions", "installation/recommended_versions"), # Requirements reference
    ("getting_started/recommended_versions", "installation/recommended_versions"),
    ("create_application", "app_dev/create_application"), # Creating an application
    ("app_boards", "app_dev/board_names"), # Board support (merged with Board names in v3.0.0)
    ("config_and_build/board_support", "app_dev/board_names"),
    ("config_and_build/board_support/index", "app_dev/board_names"),
    ("app_dev/board_support/index", "app_dev/board_names"),
    ("config_and_build/board_support/board_names", "app_dev/board_names"), # Board names (moved to top of the hierarchy in v3.0.0)
    ("app_dev/board_support/board_names", "app_dev/board_names"),
    ("boards/nordic/nrf54lv10dk/doc/index", "app_dev/board_names"), # nRF54LV10 DK (moved to Zephyr in v3.5.0)
    ("config_and_build/board_support/processing_environments", "security/tfm/processing_environments"), # Processing environments (moved under Security > TF-M in v3.0.0)
    ("app_dev/board_support/processing_environments", "security/tfm/processing_environments"),
    ("security/processing_environments", "security/tfm/processing_environments"),
    ("gs_modifying", "app_dev/config_and_build/index"), # Configuring and building (landing)
    ("getting_started/modifying", "app_dev/config_and_build/index"),
    ("config_and_build/modifying", "app_dev/config_and_build/index"),
    ("config_and_build/configuring_app/index", "app_dev/config_and_build/index"),
    ("config_and_build", "app_dev/config_and_build/index"),
    ("config_and_build/index", "app_dev/config_and_build/index"),
    ("app_build_system", "app_dev/config_and_build/config_and_build_system"), # Build and configuration system
    ("app_dev/build_and_config_system/index", "app_dev/config_and_build/config_and_build_system"),
    ("config_and_build/config_and_build_system", "app_dev/config_and_build/config_and_build_system"),
    ("config_and_build/configuring_app/cmake/index", "app_dev/config_and_build/cmake/index"), # Adding files and configuring CMake
    ("config_and_build/configuring_app/hardware/index", "app_dev/config_and_build/hardware/index"), # Configuring devicetree (landing)
    ("ug_pinctrl", "app_dev/config_and_build/hardware/pin_control"), # Pin control
    ("app_dev/pin_control/index", "app_dev/config_and_build/hardware/pin_control"),
    ("device_guides/pin_control", "app_dev/config_and_build/hardware/pin_control"),
    ("config_and_build/pin_control", "app_dev/config_and_build/hardware/pin_control"),
    ("config_and_build/configuring_app/hardware/pin_control", "app_dev/config_and_build/hardware/pin_control"),
    ("config_and_build/use_gpio_pin_directly", "app_dev/config_and_build/hardware/use_gpio_pin_directly"), # Driving a GPIO pin directly
    ("config_and_build/configuring_app/hardware/use_gpio_pin_directly", "app_dev/config_and_build/hardware/use_gpio_pin_directly"),
    ("config_and_build/configuring_app/kconfig/index", "app_dev/config_and_build/kconfig/index"), # Configuring Kconfig (landing)
    ("config_and_build/configuring_app/sysbuild/index", "app_dev/config_and_build/sysbuild/index"), # Configuring sysbuild (landing)
    ("config_and_build/configuring_app/sysbuild/sysbuild_configuring_west", "app_dev/config_and_build/sysbuild/sysbuild_configuring_west"), # Configuring sysbuild usage in west
    ("config_and_build/configuring_app/sysbuild/sysbuild_images", "app_dev/config_and_build/sysbuild/sysbuild_images"), # Sysbuild images
    ("config_and_build/configuring_app/sysbuild/zephyr_samples_sysbuild", "app_dev/config_and_build/sysbuild/zephyr_samples_sysbuild"), # Using Zephyr samples with sysbuild
    ("config_and_build/configuring_app/sysbuild/sysbuild_forced_options", "app_dev/config_and_build/sysbuild/sysbuild_forced_options"), # Sysbuild forced options
    ("config_and_build/configuring_app/building", "app_dev/config_and_build/building"), # Building an application
    ("config_and_build/configuring_app/advanced_building", "app_dev/config_and_build/building"), # Advanced building procedures (removed after 2.7.0)
    ("gs_programming", "app_dev/programming"), # Programming an application
    ("getting_started/programming", "app_dev/programming"),
    ("config_and_build/programming", "app_dev/programming"),
    ("config_and_build/companion_components", "app_dev/companion_components"), # Using companion components
    ("config_and_build/output_build_files", "app_dev/config_and_build/output_build_files"), # Output build files (image files)
    ("config_and_build/configuring_app/output_build_files", "app_dev/config_and_build/output_build_files"),
    ("ug_multi_image", "app_dev/config_and_build/sysbuild/index"), # Multi-image build using child and parent images (removed in v3.0.0)
    ("app_dev/multi_image/index", "app_dev/config_and_build/sysbuild/index"),
    ("config_and_build/multi_image", "app_dev/config_and_build/sysbuild/index"),
    ("app_dev/config_and_build/multi_image", "app_dev/config_and_build/sysbuild/index"),
    ("ug_fw_update", "app_dev/bootloaders_dfu/index"), # Firmware updates (removed after 2.5.0)
    ("app_dev/bootloaders_and_dfu/fw_update", "app_dev/bootloaders_dfu/index"),
    ("config_and_build/bootloaders_and_dfu/fw_update", "app_dev/bootloaders_dfu/index"),
    ("config_and_build/dfu/index", "app_dev/bootloaders_dfu/index"), # Device Firmware Updates (removed after 2.7.0) > Bootloaders and DFU (landing)
    ("app_dev/dfu/index", "app_dev/bootloaders_dfu/index"),
    ("app_bootloaders", "app_dev/bootloaders_dfu/index"), # Bootloaders (removed after 2.7.0) > Bootloaders and DFU (landing)
    ("app_dev/bootloaders_and_dfu/index", "app_dev/bootloaders_dfu/index"),
    ("config_and_build/bootloaders_and_dfu/index", "app_dev/bootloaders_dfu/index"),
    ("config_and_build/bootloaders_dfu/index", "app_dev/bootloaders_dfu/index"),
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib"), # MCUboot and NSIB (landing)
    ("ug_bootloader_testing", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib"), # Testing the bootloader chain (removed after 2.7.0)
    ("app_dev/bootloaders_and_dfu/bootloader_testing", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib"),
    ("config_and_build/bootloaders_and_dfu/bootloader_testing", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib"),
    ("config_and_build/bootloaders/bootloader_testing", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_mcuboot_nsib"),
    ("config_and_build/bootloaders/bootloader_quick_start", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_quick_start"), # Quick start guide
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_quick_start", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_quick_start"),
    ("config_and_build/bootloaders/bootloader_adding_sysbuild", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"), # Enabling a bootloader chain using sysbuild
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"),
    ("ug_bootloader_adding", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"), # "Enabling a bootloader chain using child and parent images (removed in v3.0.0)"
    ("app_dev/bootloaders_and_dfu/bootloader_adding", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"),
    ("config_and_build/bootloaders_and_dfu/bootloader_adding", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"),
    ("config_and_build/bootloaders/bootloader_adding", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"),
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_adding", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"),
    ("ug_bootloader", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader"), # Secure bootloader chain
    ("app_dev/bootloaders_and_dfu/bootloader", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader"),
    ("app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_adding_sysbuild"),
    ("config_and_build/bootloaders_and_dfu/bootloader", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader"),
    ("config_and_build/bootloaders/bootloader", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader"),
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader"),
    ("ug_bootloader_external_flash", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_partitioning"), # Partitioning device memory
    ("app_dev/bootloaders_and_dfu/bootloader_external_flash", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_partitioning"),
    ("config_and_build/bootloaders_and_dfu/bootloader_external_flash", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_partitioning"),
    ("config_and_build/bootloaders/bootloader_external_flash", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_partitioning"),
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_partitioning", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_partitioning"),
    ("config_and_build/dfu/dfu_image_versions", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_dfu_image_versions"), # Image versions
    ("config_and_build/bootloaders/bootloader_dfu_image_versions", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_dfu_image_versions"),
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_dfu_image_versions", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_dfu_image_versions"),
    ("ug_bootloader_config", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_config"), # Customizing the bootloader
    ("app_dev/bootloaders_and_dfu/bootloader_config", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_config"),
    ("config_and_build/bootloaders_and_dfu/bootloader_config", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_config"),
    ("config_and_build/bootloaders/bootloader_config", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_config"),
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_config", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_config"),
    ("config_and_build/bootloaders/bootloader_signature_keys", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_signature_keys"), # Signature keys
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_signature_keys", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_signature_keys"),
    ("config_and_build/bootloaders/bootloader_downgrade_protection", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_downgrade_protection"), # Downgrade protection
    ("config_and_build/bootloaders_dfu/mcuboot_nsib/bootloader_downgrade_protection", "app_dev/bootloaders_dfu/mcuboot_nsib/bootloader_downgrade_protection"),
    ("device_guides", "app_dev"), # Device configuration guides (landing; removed after 2.7.0)
    ("ug_nrf91", "app_dev/device_guides/nrf91/index"), # Developing with nRF91 Series (post-2.7.0 landing)
    ("nrf91", "app_dev/device_guides/nrf91/index"),
    ("device_guides/nrf91", "app_dev/device_guides/nrf91/index"),
    ("device_guides/nrf91/index", "app_dev/device_guides/nrf91/index"),
    ("ug_nrf9160", "app_dev/device_guides/nrf91/index"), ## Developing with nRF9160 (pre-2.7.0; removed)
    ("working_with_nrf/nrf91/nrf9160", "app_dev/device_guides/nrf91/index"),
    ("device_guides/working_with_nrf/nrf91/nrf9160", "app_dev/device_guides/nrf91/index"),
    ("ug_nrf9161", "app_dev/device_guides/nrf91/index"), ## Developing with nRF9161 (pre-2.7.0; removed)
    ("working_with_nrf/nrf91/nrf9161", "app_dev/device_guides/nrf91/index"),
    ("device_guides/working_with_nrf/nrf91/nrf9161", "app_dev/device_guides/nrf91/index"),
    ("ug_nrf91_features", "app_dev/device_guides/nrf91/nrf91_features"), # Features of nRF91 Series
    ("working_with_nrf/nrf91/nrf91_features", "app_dev/device_guides/nrf91/nrf91_features"),
    ("device_guides/working_with_nrf/nrf91/nrf91_features", "app_dev/device_guides/nrf91/nrf91_features"),
    ("device_guides/nrf91/nrf91_features", "app_dev/device_guides/nrf91/nrf91_features"),
    ("device_guides/nrf91/nrf91_board_controllers", "app_dev/device_guides/nrf91/nrf91_board_controllers"), # Configuring board controller
    ("device_guides/nrf91/nrf91_dk_updating_fw_programmer", "app_dev/device_guides/nrf91/nrf91_dk_updating_fw_programmer"), # Updating the firmware for nRF91 Series devices (landing)
    ("device_guides/nrf91/nrf91_updating_fw_programmer", "app_dev/device_guides/nrf91/nrf91_dk_updating_fw_programmer"), # Updating the DK firmware using Programmer
    ("device_guides/nrf91/nrf91_building", "app_dev/device_guides/nrf91/nrf91_building"), # Configuring and building with nRF91 Series
    ("device_guides/nrf91/nrf91_programming", "app_dev/device_guides/nrf91/nrf91_programming"), # Programming onto nRF91 Series devices
    ("device_guides/nrf91/nrf91_testing_at_client", "app_dev/device_guides/nrf91/nrf91_testing"), # Testing the cellular connection on nRF91 Series DK
    ("app_dev/device_guides/nrf91/nrf91_testing_at_client", "app_dev/device_guides/nrf91/nrf91_testing"),
    ("device_guides/working_with_nrf/nrf91/nrf91_snippet", "app_dev/device_guides/nrf91/nrf91_snippet"), # Snippets for an nRF91 Series device
    ("device_guides/nrf91/nrf91_snippet", "app_dev/device_guides/nrf91/nrf91_snippet"),
    ("device_guides/nrf91/nrf9160_external_flash", "app_dev/device_guides/nrf91/index"), # Configuring external flash memory on the nRF9160 DK (removed in v3.5.0)
    ("app_dev/device_guides/nrf91/nrf9160_external_flash", "app_dev/device_guides/nrf91/index"),
    ("ug_thingy91", "app_dev/device_guides/thingy91x/index"), ## Developing with Thingy:91 (removed in v3.5.0)
    ("working_with_nrf/nrf91/thingy91", "app_dev/device_guides/thingy91x/index"),
    ("device_guides/working_with_nrf/nrf91/thingy91", "app_dev/device_guides/thingy91x/index"),
    ("app_dev/device_guides/thingy91/index", "app_dev/device_guides/thingy91x/index"),
    ("app_dev/device_guides/thingy91/thingy91_features", "app_dev/device_guides/thingy91x/index"), # Features of Thingy:91 (removed in v3.5.0)
    ("device_guides/nrf91/thingy91_connecting", "app_dev/device_guides/thingy91x/index"), # Connecting to Thingy:91 (removed in v3.5.0)
    ("app_dev/device_guides/nrf91/thingy91_connecting", "app_dev/device_guides/thingy91x/index"),
    ("app_dev/device_guides/thingy91/thingy91_connecting", "app_dev/device_guides/thingy91x/index"),
    ("app_dev/device_guides/thingy91/thingy91_cloud_connecting", "app_dev/device_guides/thingy91x/index"), # Connecting Thingy:91 to nRF Cloud (removed in v3.5.0)
    ("device_guides/nrf91/thingy91_updating_fw_programmer", "app_dev/device_guides/thingy91x/index"), # Updating the Thingy:91 firmware using Programmer (removed in v3.2.0)
    ("app_dev/device_guides/nrf91/thingy91_updating_fw_programmer", "app_dev/device_guides/thingy91x/index"),
    ("app_dev/device_guides/thingy91/thingy91_updating_fw_programmer", "app_dev/device_guides/thingy91x/index"),
    ("app_dev/device_guides/thingy91/thingy91_updating_fw_celmon", "app_dev/device_guides/thingy91x/index"), # Updating the Thingy:91 firmware using Cellular Monitor (removed in v3.5.0)
    ("app_dev/device_guides/thingy91/thingy91_building_programming", "app_dev/device_guides/thingy91x/index"), # Building and programming with Thingy:91 (removed in v3.5.0)
    ("device_guides/nrf91/thingy91x_updating_fw_programmer", "app_dev/device_guides/thingy91x/thingy91x_updating_fw_programmer"), # Updating the Thingy:91 X firmware using nRF Util
    ("ug_nrf70", "app_dev/device_guides/nrf70/index"), ## Developing with nRF70 Series (post-2.7.0 landing)
    ("device_guides/nrf70", "app_dev/device_guides/nrf70/index"),
    ("device_guides/nrf70/index", "app_dev/device_guides/nrf70/index"),
    ("ug_nrf70_developing", "app_dev/device_guides/nrf70/index"), ## Developing with nRF70 Series (pre-2.7.0 landing; removed)
    ("working_with_nrf/nrf70/developing/index", "app_dev/device_guides/nrf70/index"),
    ("device_guides/working_with_nrf/nrf70/developing/index", "app_dev/device_guides/nrf70/index"),
    ("ug_nrf70_features", "app_dev/device_guides/nrf70/features"), # Features of nRF70 Series
    ("working_with_nrf/nrf70/features", "app_dev/device_guides/nrf70/features"),
    ("device_guides/working_with_nrf/nrf70/features", "app_dev/device_guides/nrf70/features"),
    ("device_guides/nrf70/features", "app_dev/device_guides/nrf70/features"),
    ("device_guides/working_with_nrf/nrf70/developing/stack_partitioning", "app_dev/device_guides/nrf70/stack_partitioning"), # Networking stack partitioning
    ("device_guides/nrf70/stack_partitioning", "app_dev/device_guides/nrf70/stack_partitioning"),
    ("ug_nrf7002_constrained", "app_dev/device_guides/nrf70/constrained"), # Host device considerations
    ("working_with_nrf/nrf70/developing/constrained", "app_dev/device_guides/nrf70/constrained"),
    ("device_guides/working_with_nrf/nrf70/developing/constrained", "app_dev/device_guides/nrf70/constrained"),
    ("device_guides/nrf70/constrained", "app_dev/device_guides/nrf70/constrained"),
    ("device_guides/working_with_nrf/nrf70/developing/fw_patches_ext_flash", "app_dev/device_guides/nrf70/fw_patches_ext_flash"), # Firmware patches in the external memory
    ("device_guides/nrf70/fw_patches_ext_flash", "app_dev/device_guides/nrf70/fw_patches_ext_flash"),
    ("device_guides/working_with_nrf/nrf70/developing/nrf70_fw_patch_update", "app_dev/device_guides/nrf70/index"), # Firmware patch update
    ("device_guides/nrf70/nrf70_fw_patch_update", "app_dev/device_guides/nrf70/index"),
    ("device_guides/working_with_nrf/nrf70/developing/power_profiling", "app_dev/device_guides/nrf70/power_profiling"), # Power profiling of nRF7002 DK
    ("device_guides/nrf70/power_profiling", "app_dev/device_guides/nrf70/power_profiling"),
    ("device_guides/working_with_nrf/nrf70/nrf7002ek_gs", "app_dev/device_guides/nrf70/nrf7002ek_dev_guide"), # Developing with nRF7002 EK
    ("device_guides/nrf70/nrf7002ek_dev_guide", "app_dev/device_guides/nrf70/nrf7002ek_dev_guide"),
    ("device_guides/working_with_nrf/nrf70/nrf7002eb_gs", "app_dev/device_guides/nrf70/nrf7002eb_dev_guide"), # Developing with nRF7002 EB
    ("device_guides/nrf70/nrf7002eb_dev_guide", "app_dev/device_guides/nrf70/nrf7002eb_dev_guide"),
    ("device_guides/nrf54l", "app_dev/device_guides/nrf54l/index"), # Developing with nRF54L Series
    ("app_dev/device_guides/nrf54l", "app_dev/device_guides/nrf54l/index"),
    ("device_guides/working_with_nrf/nrf54l/features", "app_dev/device_guides/nrf54l/index"), # Features of the nRF54L15 DK
    ("app_dev/device_guides/working_with_nrf/nrf54l/features", "app_dev/device_guides/nrf54l/index"),
    ("app_dev/device_guides/nrf54l/features", "app_dev/device_guides/nrf54l/index"),
    ("device_guides/working_with_nrf/nrf54l/nrf54l15_gs", "gsg_guides"), # Getting started with nRF54L15 PDK (removed after 2.8.0)
    ("app_dev/device_guides/working_with_nrf/nrf54l/nrf54l15_gs", "gsg_guides"),
    ("device_guides/working_with_nrf/nrf54l/testing_dfu", "app_dev/device_guides/nrf54l/fota_update"), # Testing the DFU solution (removed after 2.8.0)
    ("app_dev/device_guides/working_with_nrf/nrf54l/testing_dfu", "app_dev/device_guides/nrf54l/fota_update"),
    ("app_dev/device_guides/nrf54l/testing_dfu", "app_dev/device_guides/nrf54l/fota_update"),
    ("app_dev/device_guides/nrf54l/snippets", "app_dev/device_guides/nrf54l/index"), # Snippets for nRF54L05 and nRF54L10 (removed after 2.8.0)
    ("app_dev/device_guides/nrf54l/cryptography", "app_dev/device_guides/kmu_guides/kmu_cracen_overview"), # Cryptography (replaced after 3.2.0 with KMU guides)
    ("app_dev/device_guides/nrf54l/kmu_basics", "app_dev/device_guides/kmu_guides/kmu_cracen_overview"), # KMU basics (replaced after 3.2.0 with KMU guides)
    ("app_dev/device_guides/nrf54l/kmu_provision", "app_dev/device_guides/kmu_guides/kmu_provisioning_overview"), # KMU provisioning (replaced after 3.2.0 with KMU guides)
    ("app_dev/device_guides/nrf54l/ecies_x25519", "app_dev/device_guides/nrf54l/ecies"),
    ("ug_nrf53", "app_dev/device_guides/nrf53/index"), # Developing with nRF53 Series (landing)
    ("nrf53", "app_dev/device_guides/nrf53/index"),
    ("device_guides/nrf53", "app_dev/device_guides/nrf53/index"),
    ("device_guides/nrf53/index", "app_dev/device_guides/nrf53/index"),
    ("ug_nrf5340", "app_dev/device_guides/nrf53/index"),
    ("working_with_nrf/nrf53/nrf5340", "app_dev/device_guides/nrf53/index"),
    ("device_guides/working_with_nrf/nrf53/nrf5340", "app_dev/device_guides/nrf53/index"),
    ("device_guides/nrf53/index", "app_dev/device_guides/nrf53/index"),
    ("ug_thingy53", "app_dev/device_guides/thingy53/index"), # Developing with Thingy:53 (removed for 2.7.0)
    ("working_with_nrf/nrf53/thingy53", "app_dev/device_guides/thingy53/index"),
    ("device_guides/working_with_nrf/nrf53/thingy53", "app_dev/device_guides/thingy53/index"),
    ("device_guides/nrf53/features_nrf53", "app_dev/device_guides/nrf53/features_nrf53"), # Features of nRF53 Series
    ("device_guides/nrf53/building_nrf53", "app_dev/device_guides/nrf53/building_nrf53"), # Building and programming with nRF53 Series
    ("device_guides/nrf53/fota_update_nrf5340", "app_dev/device_guides/nrf53/fota_update_nrf5340"), # FOTA updates with nRF5340 DK
    ("device_guides/nrf53/multi_image_nrf5340", "app_dev/config_and_build/sysbuild/index"), # Multi-image builds on the nRF5340 DK using child and parent images (removed in v3.0.0)
    ("device_guides/nrf53/simultaneous_multi_image_dfu_nrf5340", "app_dev/device_guides/nrf53/simultaneous_multi_image_dfu_nrf5340"), # Simultaneous multi-image DFU with nRF5340 DK
    ("device_guides/nrf53/serial_recovery", "app_dev/device_guides/nrf53/serial_recovery"), # MCUboot’s serial recovery of the networking core image
    ("device_guides/nrf53/logging_nrf5340", "app_dev/device_guides/nrf53/logging_nrf5340"), # Getting logging output with nRF5340 DK
    ("device_guides/nrf53/thingy53_application_guide", "app_dev/device_guides/thingy53/thingy53_application_guide"), # Application guide for Thingy:53
    ("app_dev/device_guides/nrf53/multi_image_nrf5340", "app_dev/config_and_build/sysbuild/index"),
    ("app_dev/device_guides/nrf53/thingy53_application_guide", "app_dev/device_guides/thingy53/thingy53_application_guide"),
    ("device_guides/working_with_nrf/nrf53/qspi_xip_guide", "app_dev/device_guides/nrf53/qspi_xip_guide_nrf5340"), # External execute in place (XIP) configuration on the nRF5340 SoC
    ("device_guides/nrf53/qspi_xip_guide_nrf5340", "app_dev/device_guides/nrf53/qspi_xip_guide_nrf5340"),
    ("ug_nrf52", "app_dev/device_guides/nrf52/index"), # Developing with nRF52 Series (landing)
    ("nrf52", "app_dev/device_guides/nrf52/index"),
    ("device_guides/nrf52", "app_dev/device_guides/nrf52/index"),
    ("device_guides/nrf52/index", "app_dev/device_guides/nrf52/index"),
    ("ug_nrf52_developing", "app_dev/device_guides/nrf52/index"),
    ("working_with_nrf/nrf52/developing", "app_dev/device_guides/nrf52/index"),
    ("device_guides/working_with_nrf/nrf52/developing", "app_dev/device_guides/nrf52/index"),
    ("ug_nrf52_features", "app_dev/device_guides/nrf52/features"), # Features of nRF52 Series
    ("working_with_nrf/nrf52/features", "app_dev/device_guides/nrf52/features"),
    ("device_guides/working_with_nrf/nrf52/features", "app_dev/device_guides/nrf52/features"),
    ("device_guides/nrf52/features", "app_dev/device_guides/nrf52/features"),
    ("device_guides/nrf52/building", "app_dev/device_guides/nrf52/building"), # Building and programming on nRF52 Series devices
    ("device_guides/nrf52/fota_update", "app_dev/device_guides/nrf52/fota_update"), # FOTA updates on nRF52 Series devices
    ("device_guides/pmic", "app_dev/device_guides/pmic/index"), # Developing with PMICs (landing)
    ("device_guides/pmic/index", "app_dev/device_guides/pmic/index"),
    ("device_guides/working_with_pmic/npm1300/developing", "app_dev/device_guides/pmic/npm1300"), # Developing with the nPM1300 PMIC
    ("device_guides/working_with_pmic/npm1300/features", "app_dev/device_guides/pmic/npm1300"),
    ("device_guides/working_with_pmic/npm1300/gs", "app_dev/device_guides/pmic/npm1300"),
    ("device_guides/pmic/npm1300", "app_dev/device_guides/pmic/npm1300"),
    ("ug_radio_fem", "app_dev/device_guides/fem/index"), # Developing with Front-End Modules (landing)
    ("device_guides/fem/fem_software_support", "app_dev/device_guides/fem/fem_software_support"), # Enabling FEM support (landing)
    ("app_dev/working_with_fem/index", "app_dev/device_guides/fem/index"),
    ("device_guides/working_with_fem", "app_dev/device_guides/fem/index"),
    ("device_guides/fem/index", "app_dev/device_guides/fem/index"),
    ("device_guides/fem/fem_mpsl_fem_only", "app_dev/device_guides/fem/fem_mpsl_fem_only"), # MPSL FEM-only configuration
    ("device_guides/fem/fem_nrf21540_gpio", "app_dev/device_guides/fem/fem_nrf21540_gpio"), # Enabling GPIO mode support for nRF21540
    ("device_guides/fem/fem_nrf21540_gpio_spi", "app_dev/device_guides/fem/fem_nrf21540_gpio_spi"), # Enabling GPIO+SPI mode support for nRF21540
    ("device_guides/fem/fem_nRF21540_optional_properties", "app_dev/device_guides/fem/fem_nRF21540_optional_properties"), # Optional FEM properties for nRF21540 GPIO and GPIO+SPI
    ("device_guides/fem/fem_simple_gpio", "app_dev/device_guides/fem/fem_simple_gpio"), # Enabling support for front-end modules using Simple GPIO interface
    ("device_guides/fem/fem_incomplete_connections", "app_dev/device_guides/fem/fem_incomplete_connections"), # Use case of incomplete physical connections to the FEM module
    ("device_guides/fem/fem_power_models", "app_dev/device_guides/fem/fem_power_models"), # Using FEM power models
    ("device_guides/fem/21540ek_dev_guide", "app_dev/device_guides/fem/21540ek_dev_guide"), # Developing with the nRF21540 EK
    ("config_and_build/board_support/defining_custom_board", "app_dev/device_guides/custom/defining_custom_board"), # Defining custom board
    ("app_dev/board_support/defining_custom_board", "app_dev/device_guides/custom/defining_custom_board"),
    ("ug_radio_coex", "app_dev/device_guides/wifi_coex"), # Coexistence of short-range radio and other radios
    ("app_dev/wifi_coex/index", "app_dev/device_guides/wifi_coex"),
    ("device_guides/wifi_coex", "app_dev/device_guides/wifi_coex"),
    ("gs_testing", "test_and_optimize"), # Testing and optimization (landing)
    ("getting_started/testing", "test_and_optimize"),
    ("test_and_optimize/testing", "test_and_optimize"),
    ("ug_logging", "test_and_optimize/logging"), # Logging in nRF Connect SDK
    ("app_dev/logging/index", "test_and_optimize/logging"),
    ("ug_unity_testing", "test_and_optimize/test_framework/testing_unity_cmock"), # Writing tests with Unity and CMock
    ("app_dev/testing_unity_cmock/index", "test_and_optimize/test_framework/testing_unity_cmock"),
    ("test_and_optimize/testing_unity_cmock", "test_and_optimize/test_framework/testing_unity_cmock"),
    ("app_opt", "test_and_optimize/optimizing/index"), # Optimizing application (landing)
    ("app_dev/optimizing/index", "test_and_optimize/optimizing/index"),
    ("app_memory", "test_and_optimize/optimizing/memory"), # Memory footpring optimization
    ("app_dev/optimizing/memory", "test_and_optimize/optimizing/memory"),
    ("app_power_opt", "test_and_optimize/optimizing/power"), # Power optimization
    ("app_dev/optimizing/power", "test_and_optimize/optimizing/power"),
    ("security_chapter", "security"), # Security (landing)
    ("security/security", "security"), # Security (subpage -- removed in v2.8.0)
    ("libraries/nrf_security/doc/drivers", "security/crypto/drivers"), # Cryptographic drivers ("nRF Security drivers" before v3.1.0)
    ("libraries/security/nrf_security/doc/drivers", "security/crypto/drivers"),
    ("ug_tfm", "security/tfm/index"), # Running applications with Trusted Firmware-M (split into multiple files in v3.0.0)
    ("app_dev/tfm/index", "security/tfm/index"),
    ("security/tfm", "security/tfm/index"),
    ("security/tfm/tfm", "security/tfm/index"),
    ("app_dev/ap_protect/index", "security/ap_protect"), # Enabling access port protection mechanism
    ("security/trusted_storage", "security/secure_storage"), # Secure storage in the |NCS| (renamed from Trusted storage)
    ("ug_ble_controller", "protocols/bt/index"), # Bluetooth LE Controller
    ("protocols/ble/index", "protocols/bt/index"),
    ("protocols/bt/ble/index", "protocols/bt/bt_stack_arch"),
    ("protocols/bt/ble/radio_notification_conn_cb", "libraries/bluetooth/radio_notification_conn_cb"),
    ("ug_bt_mesh", "protocols/bt/bt_mesh/index"), # Bluetooth Mesh (landing)
    ("protocols/bt_mesh/index", "protocols/bt/bt_mesh/index"),
    ("ug_bt_mesh_supported_features", "protocols/bt/bt_mesh/overview/index"), # Supported Bluetooth Mesh features (file removed; part of the overview index page now)
    ("protocols/bt_mesh/supported_features", "protocols/bt/bt_mesh/overview/index"),
    ("protocols/bt/bt_mesh/supported_features", "protocols/bt/bt_mesh/overview/index"),
    ("ug_bt_mesh_concepts", "protocols/bt/bt_mesh/overview/topology"), # Bluetooth Mesh concepts
    ("protocols/bt_mesh/concepts", "protocols/bt/bt_mesh/overview/topology"),
    ("protocols/bt/bt_mesh/concepts", "protocols/bt/bt_mesh/overview/topology"),
    ("ug_bt_mesh_architecture", "protocols/bt/bt_mesh/overview/architecture"), # Bluetooth Mesh stack architecture
    ("protocols/bt_mesh/architecture", "protocols/bt/bt_mesh/overview/architecture"),
    ("protocols/bt/bt_mesh/architecture", "protocols/bt/bt_mesh/overview/architecture"),
    ("ug_bt_mesh_configuring", "protocols/bt/bt_mesh/configuring"), # Configuring Bluetooth Mesh in nRF Connect SDK
    ("protocols/bt_mesh/configuring", "protocols/bt/bt_mesh/configuring"),
    ("ug_bt_mesh_model_config_app", "protocols/bt/bt_mesh/model_config_app"), # Configuring mesh models using the nRF Mesh mobile app
    ("protocols/bt_mesh/model_config_app", "protocols/bt/bt_mesh/model_config_app"),
    ("ug_bt_mesh_fota", "protocols/bt/bt_mesh/fota"), # Performing Device Firmware Updates (DFU) in Bluetooth Mesh
    ("protocols/bt_mesh/fota", "protocols/bt/bt_mesh/fota"),
    ("ug_bt_mesh_node_removal", "protocols/bt/bt_mesh/node_removal"), # Removing a node from a mesh network
    ("protocols/bt_mesh/node_removal", "protocols/bt/bt_mesh/node_removal"),
    ("ug_bt_mesh_vendor_model", "protocols/bt/bt_mesh/vendor_model/index"), # Creating a new model (landing)
    ("protocols/bt_mesh/vendor_model/index", "protocols/bt/bt_mesh/vendor_model/index"),
    ("ug_bt_mesh_vendor_model_dev_overview", "protocols/bt/bt_mesh/vendor_model/dev_overview"), # Vendor model development overview
    ("protocols/bt_mesh/vendor_model/dev_overview", "protocols/bt/bt_mesh/vendor_model/dev_overview"),
    ("ug_bt_mesh_vendor_model_chat_sample_walk_through", "protocols/bt/bt_mesh/vendor_model/chat_sample_walk_through"), # Chat sample walk-through
    ("protocols/bt_mesh/vendor_model/chat_sample_walk_through", "protocols/bt/bt_mesh/vendor_model/chat_sample_walk_through"),
    ("ug_bt_mesh_reserved_ids", "protocols/bt/bt_mesh/overview/reserved_ids"), # Reserved vendor model IDs and opcodes
    ("protocols/bt_mesh/reserved_ids", "protocols/bt/bt_mesh/overview/reserved_ids"),
    ("protocols/bt/bt_mesh/reserved_ids", "protocols/bt/bt_mesh/overview/reserved_ids"),
    ("ug_bt_mesh_nlc", "protocols/bt/bt_mesh/overview/nlc"), # Networked Lighting Control profiles
    ("protocols/bt/bt_mesh/nlc", "protocols/bt/bt_mesh/overview/nlc"),
    ("ug_esb", "protocols/esb/index"), # Enhanced ShockBurst (ESB) (landing)
    ("ug_gz", "protocols/gazell/index"), # Gazell (landing)
    ("ug_gzll", "protocols/gazell/gzll"), # Gazell Link Layer
    ("ug_gzp", "protocols/gazell/gzp"), # Gazell Pairing
    ("test_and_optimize/optimizing/power_nrf91", "protocols/lte/power_nrf91"), # Power profiling cellular applications (moved from Test and optimizing general section)
    ("ug_matter", "releases_and_maturity/migration/migration_ncs_matter"), # Matter (landing)
    ("ug_matter_intro_overview", "releases_and_maturity/migration/migration_ncs_matter"), # Matter overview (landing)
    ("ug_matter_overview_architecture", "releases_and_maturity/migration/migration_ncs_matter"), # Matter architecture
    ("ug_matter_overview_data_model", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Data Model and device types
    ("ug_matter_overview_int_model", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Interaction Model and interaction types
    ("ug_matter_overview_network_topologies", "releases_and_maturity/migration/migration_ncs_matter"), # Matter network topology and concepts
    ("ug_matter_overview_security", "releases_and_maturity/migration/migration_ncs_matter"), # Matter network security
    ("ug_matter_overview_commissioning", "releases_and_maturity/migration/migration_ncs_matter"), # Matter network commissioning
    ("ug_matter_overview_multi_fabrics", "releases_and_maturity/migration/migration_ncs_matter"), # Matter multiple fabrics feature
    ("ug_matter_overview_dfu", "releases_and_maturity/migration/migration_ncs_matter"), # Matter OTA
    ("ug_matter_overview_dev_model", "releases_and_maturity/migration/migration_ncs_matter"), # Matter development model and compatible ecosystems
    ("ug_matter_overview_architecture_integration", "releases_and_maturity/migration/migration_ncs_matter"), # Matter integration in the nRF Connect SDK
    ("ug_matter_intro_gs", "releases_and_maturity/migration/migration_ncs_matter"), # Getting started with Matter (landing)
    ("ug_matter_hw_requirements", "releases_and_maturity/migration/migration_ncs_matter"), # Matter hardware and memory requirements
    ("ug_matter_gs_testing", "releases_and_maturity/migration/migration_ncs_matter"), # Testing Matter in the nRF Connect SDK (landing)
    ("ug_matter_gs_testing_thread_separate_linux_macos", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Thread: Configuring Border Router and Linux/macOS controller on separate devices
    ("ug_matter_gs_testing_thread_one_otbr", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Thread: Configuring Border Router and controller on one device
    ("ug_matter_gs_testing_wifi_pc", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Wi-Fi: Configuring CHIP Tool for Linux or macOS
    ("ug_matter_gs_testing_thread_separate_otbr_android", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Thread: Configuring Border Router and Android controller on separate devices (removed after 2.2.0)
    ("ug_matter_gs_testing_wifi_mobile", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Wi-Fi: Configuring CHIP Tool for Android (removed after 2.2.0)
    ("ug_matter_gs_tools", "releases_and_maturity/migration/migration_ncs_matter"), # Matter tools
    ("protocols/matter/getting_started/manufacturer_cluster_editor_tool", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Cluster Editor tool page (removed for v3.1.0)
    ("ug_matter_gs_kconfig", "releases_and_maturity/migration/migration_ncs_matter"), # Enabling Matter in Kconfig
    ("ug_matter_gs_advanced_kconfigs", "releases_and_maturity/migration/migration_ncs_matter"), # Advanced Matter Kconfig options
    ("ug_matter_gs_adding_clusters", "releases_and_maturity/migration/migration_ncs_matter"), # Adding clusters to Matter application
    ("ug_matter_intro_device", "releases_and_maturity/migration/migration_ncs_matter"), # How to create Matter end product
    ("ug_matter_device_prerequisites", "releases_and_maturity/migration/migration_ncs_matter"), # Matter device development prerequisites
    ("ug_matter_device_factory_provisioning", "releases_and_maturity/migration/migration_ncs_matter"), # Factory provisioning in Matter
    ("ug_matter_device_attestation", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Device Attestation
    ("ug_matter_device_dcl", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Distributed Compliance Ledger
    ("ug_matter_device_certification", "releases_and_maturity/migration/migration_ncs_matter"), # Matter certification
    ("ug_matter_ecosystems_certification", "releases_and_maturity/migration/migration_ncs_matter"), # Ecosystems certification
    ("ug_matter_device_bootloader", "releases_and_maturity/migration/migration_ncs_matter"), # Bootloader configuration in Matter
    ("protocols/matter/end_product/attestation", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Device Attestation (page removed)
    ("protocols/matter/end_product/bootloader", "releases_and_maturity/migration/migration_ncs_matter"), # Bootloader configuration in Matter (page removed)
    ("protocols/matter/end_product/certification", "releases_and_maturity/migration/migration_ncs_matter"), # Matter certification (page removed)
    ("protocols/matter/end_product/configuring_cd", "releases_and_maturity/migration/migration_ncs_matter"), # Configuring a Certification Declaration in Matter (page removed)
    ("protocols/matter/end_product/dcl", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Distributed Compliance Ledger (page removed)
    ("protocols/matter/end_product/ecosystems_certification", "releases_and_maturity/migration/migration_ncs_matter"), # Ecosystems certification (page removed)
    ("protocols/matter/end_product/factory_provisioning", "releases_and_maturity/migration/migration_ncs_matter"), # Factory provisioning in Matter (page removed)
    ("protocols/matter/end_product/index", "releases_and_maturity/migration/migration_ncs_matter"), # How to create Matter end product (landing, page removed)
    ("protocols/matter/end_product/last_fabric_removal_delegate", "releases_and_maturity/migration/migration_ncs_matter"), # Last fabric removal delegate in Matter (page removed)
    ("protocols/matter/end_product/platform_dmp_cert", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Device Multiprotocol certification (page removed)
    ("protocols/matter/end_product/prerequisites", "releases_and_maturity/migration/migration_ncs_matter"), # Matter device development prerequisites (page removed)
    ("protocols/matter/end_product/security", "releases_and_maturity/migration/migration_ncs_matter"), # Matter end product security (page removed)
    ("protocols/matter/end_product/test_event_triggers", "releases_and_maturity/migration/migration_ncs_matter"), # Matter test event triggers (page removed)
    ("protocols/matter/end_product/versioning", "releases_and_maturity/migration/migration_ncs_matter"), # Matter versioning (page removed)
    ("protocols/matter/end_product/watchdog", "releases_and_maturity/migration/migration_ncs_matter"), # Watchdog in Matter (page removed)
    ("protocols/matter/getting_started/adding_bt_services", "releases_and_maturity/migration/migration_ncs_matter"), # Adding Bluetooth LE services to a Matter application (page removed)
    ("protocols/matter/getting_started/adding_clusters", "releases_and_maturity/migration/migration_ncs_matter"), # Adding clusters to Matter application (page removed)
    ("protocols/matter/getting_started/advanced_kconfigs", "releases_and_maturity/migration/migration_ncs_matter"), # Advanced Matter Kconfig options (page removed)
    ("protocols/matter/getting_started/custom_clusters", "releases_and_maturity/migration/migration_ncs_matter"), # Creating custom clusters in Matter (page removed)
    ("protocols/matter/getting_started/ecosystem_compatibility_testing", "releases_and_maturity/migration/migration_ncs_matter"), # Matter ecosystem compatibility testing (page removed)
    ("protocols/matter/getting_started/hw_requirements", "releases_and_maturity/migration/migration_ncs_matter"), # Matter hardware and memory requirements (page removed)
    ("protocols/matter/getting_started/index", "releases_and_maturity/migration/migration_ncs_matter"), # Getting started with Matter (landing, page removed)
    ("protocols/matter/getting_started/kconfig", "releases_and_maturity/migration/migration_ncs_matter"), # Enabling Matter in Kconfig (page removed)
    ("protocols/matter/getting_started/low_power_configuration", "releases_and_maturity/migration/migration_ncs_matter"), # Matter low power configuration (page removed)
    ("protocols/matter/getting_started/matter_api", "releases_and_maturity/migration/migration_ncs_matter"), # Matter API (page removed)
    ("protocols/matter/getting_started/memory_optimization", "releases_and_maturity/migration/migration_ncs_matter"), # Matter memory optimization (page removed)
    ("protocols/matter/getting_started/testing/index", "releases_and_maturity/migration/migration_ncs_matter"), # Testing Matter in the nRF Connect SDK (landing, page removed)
    ("protocols/matter/getting_started/testing/thread_one_otbr", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Thread: Configuring Border Router and controller on one device (page removed)
    ("protocols/matter/getting_started/testing/thread_separate_otbr_linux_macos", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Thread: Configuring Border Router and Linux/macOS controller on separate devices (page removed)
    ("protocols/matter/getting_started/testing/wifi_pc", "releases_and_maturity/migration/migration_ncs_matter"), # Matter over Wi-Fi: Configuring CHIP Tool for Linux or macOS (page removed)
    ("protocols/matter/getting_started/tools", "releases_and_maturity/migration/migration_ncs_matter"), # Matter tools (page removed)
    ("protocols/matter/getting_started/transmission_power", "releases_and_maturity/migration/migration_ncs_matter"), # Matter transmission power (page removed)
    ("protocols/matter/overview/architecture", "releases_and_maturity/migration/migration_ncs_matter"), # Matter architecture (page removed)
    ("protocols/matter/overview/bridge", "releases_and_maturity/migration/migration_ncs_matter"), # Matter bridge (page removed)
    ("protocols/matter/overview/commissioning", "releases_and_maturity/migration/migration_ncs_matter"), # Matter network commissioning (page removed)
    ("protocols/matter/overview/data_model", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Data Model and device types (page removed)
    ("protocols/matter/overview/dev_model", "releases_and_maturity/migration/migration_ncs_matter"), # Matter development model and compatible ecosystems (page removed)
    ("protocols/matter/overview/dfu", "releases_and_maturity/migration/migration_ncs_matter"), # Matter OTA (page removed)
    ("protocols/matter/overview/group_communication", "releases_and_maturity/migration/migration_ncs_matter"), # Matter group communication (page removed)
    ("protocols/matter/overview/index", "releases_and_maturity/migration/migration_ncs_matter"), # Matter overview (landing, page removed)
    ("protocols/matter/overview/int_model", "releases_and_maturity/migration/migration_ncs_matter"), # Matter Interaction Model and interaction types (page removed)
    ("protocols/matter/overview/integration", "releases_and_maturity/migration/migration_ncs_matter"), # Matter integration in the nRF Connect SDK (page removed)
    ("protocols/matter/overview/multi_fabrics", "releases_and_maturity/migration/migration_ncs_matter"), # Matter multiple fabrics feature (page removed)
    ("protocols/matter/overview/network_topologies", "releases_and_maturity/migration/migration_ncs_matter"), # Matter network topology and concepts (page removed)
    ("protocols/matter/overview/security", "releases_and_maturity/migration/migration_ncs_matter"), # Matter network security (page removed)
    ("ug_multiprotocol_support", "protocols/multiprotocol/index"), # Multiprotocol support (landing page in Protocols)
    ("ug_nfc", "protocols/nfc/index"), # Near Field Communication (NFC)
    ("ug_thread", "protocols/thread/index"), # Thread (landing)
    ("ug_thread_overview", "protocols/thread/overview/index"), # OpenThread overview (landing)
    ("ug_thread_supported_features", "protocols/thread/overview/supported_features"), # Supported Thread features
    ("ug_thread_architectures", "protocols/thread/overview/architectures"), # OpenThread architectures
    ("ug_thread_communication", "protocols/thread/overview/communication"), # OpenThread co-processor communication
    ("ug_thread_ot_integration", "protocols/thread/overview/ot_integration"), # OpenThread integration
    ("ug_thread_ot_memory", "protocols/thread/overview/ot_memory"), # OpenThread memory requirements
    ("ug_thread_commissioning", "protocols/thread/overview/commissioning"), # OpenThread commissioning
    ("ug_thread_configuring", "protocols/thread/configuring"), # Configuring Thread in the nRF Connect SDK
    ("ug_thread_prebuilt_libs", "protocols/thread/prebuilt_libs"), # Pre-build libraries
    ("ug_thread_tools", "protocols/thread/tools"), # Thread tools
    ("ug_thread_certification", "protocols/thread/certification"), # Thread certification
    ("ug_wifi", "protocols/wifi/index"), # Wi-Fi (landing)
    ("ug_nrf70_developing_powersave", "protocols/wifi/station_mode/powersave"), # Operating in power save modes
    ("working_with_nrf/nrf70/developing/powersave", "protocols/wifi/station_mode/powersave"),
    ("device_guides/working_with_nrf/nrf70/developing/powersave", "protocols/wifi/station_mode/powersave"),
    ("protocols/wifi/powersave", "protocols/wifi/station_mode/powersave"),
    ("device_guides/working_with_nrf/nrf70/developing/scan_operation", "protocols/wifi/scan_mode/scan_operation"), # Optimizing scan operation
    ("protocols/wifi/scan_operation", "protocols/wifi/scan_mode/scan_operation"),
    ("device_guides/working_with_nrf/nrf70/developing/sap", "protocols/wifi/sap_mode/sap"), # SoftAP mode
    ("protocols/wifi/sap", "protocols/wifi/sap_mode/sap"),
    ("device_guides/working_with_nrf/nrf70/developing/raw_tx_operation", "protocols/wifi/advanced_modes/raw_tx_operation"), # Raw IEEE 802.11 packet transmission
    ("protocols/wifi/raw_tx_operation", "protocols/wifi/advanced_modes/raw_tx_operation"),
    ("protocols/wifi/sniffer_rx_operation", "protocols/wifi/advanced_modes/sniffer_rx_operation"), # Raw IEEE 802.11 packet reception using Monitor mode
    ("device_guides/working_with_nrf/nrf70/developing/regulatory_support", "protocols/wifi/regulatory_support"), # Operating with regulatory support
    ("device_guides/working_with_nrf/nrf70/developing/debugging", "app_dev/device_guides/nrf70/wifi_debugging"), # Debugging
    ("protocols/wifi/debugging", "app_dev/device_guides/nrf70/wifi_debugging"), # Wi-Fi debugging moved to Developing with nRF70 Series
    ("protocols/wifi/stack_configuration", "app_dev/device_guides/nrf70/wifi_stack_configuration"), # Wi-Fi stack configuration and performance moved to Developing with nRF70 Series
    ("protocols/wifi/wifi_certification", "app_dev/device_guides/nrf70/wifi_certification"), # Wi-Fi certification moved to Developing with nRF70 Series
    ("ug_zigbee", "protocols/zigbee/index"), # Zigbee (landing)
    ("ug_zigbee_qsg", "protocols/zigbee/index"), # Zigbee quick start guide (removed after v3.0.0)
    ("protocols/zigbee/qsg", "protocols/zigbee/index"),
    ("ug_zigbee_supported_features", "protocols/zigbee/index"), # Supported Zigbee features (removed after v3.0.0)
    ("protocols/zigbee/supported_features", "protocols/zigbee/index"),
    ("ug_zigbee_architectures", "protocols/zigbee/index"), # Zigbee architectures (removed after v3.0.0)
    ("protocols/zigbee/architectures", "protocols/zigbee/index"),
    ("ug_zigbee_commissioning", "protocols/zigbee/index"), # Zigbee commissioning (removed after v3.0.0)
    ("protocols/zigbee/commissioning", "protocols/zigbee/index"),
    ("ug_zigbee_memory", "protocols/zigbee/index"), # Zigbee memory requirements (removed after v3.0.0)
    ("protocols/zigbee/memory", "protocols/zigbee/index"),
    ("ug_zigbee_configuring", "protocols/zigbee/index"), # Configuring Zigbee in nRF Connect SDK (removed after v3.0.0)
    ("protocols/zigbee/configuring", "protocols/zigbee/index"),
    ("ug_zigbee_configuring_libraries", "protocols/zigbee/index"), # Configuring Zigbee libraries in nRF Connect SDK (removed after v3.0.0)
    ("protocols/zigbee/configuring_libraries", "protocols/zigbee/index"),
    ("ug_zigbee_configuring_zboss_traces", "protocols/zigbee/index"), # Configuring ZBOSS traces in nRF Connect SDK (removed after v3.0.0)
    ("protocols/zigbee/configuring_zboss_traces", "protocols/zigbee/index"),
    ("ug_zigbee_adding_clusters", "protocols/zigbee/index"), # Adding ZCL clusters to application (removed after 2.5.0)
    ("protocols/zigbee/adding_clusters", "protocols/zigbee/index"),
    ("ug_zigbee_other_ecosystems", "protocols/zigbee/index"), # Configuring Zigbee samples for other ecosystems (removed after v3.0.0)
    ("protocols/zigbee/other_ecosystems", "protocols/zigbee/index"),
    ("ug_zigbee_tools", "protocols/zigbee/index"), # Zigbee tools (removed after v3.0.0)
    ("protocols/zigbee/tools", "protocols/zigbee/index"),
    ("applications/nrf5340_audio/README", "applications/nrf_audio/index"), # nRF Audio applications (landing)
    ("applications/nrf5340_audio/index", "applications/nrf_audio/index"),
    ("applications/nrf5340_audio/doc/audio_api", "applications/nrf_audio/doc/audio_api"),
    ("applications/nrf5340_audio/doc/configuration_options", "applications/nrf_audio/doc/configuration_options"),
    ("applications/nrf5340_audio/doc/adapting_application", "applications/nrf_audio/doc/adapting_application"),
    ("applications/nrf5340_audio/doc/building", "applications/nrf_audio/doc/building"),
    ("applications/nrf5340_audio/doc/configuration", "applications/nrf_audio/doc/configuration"),
    ("applications/nrf5340_audio/doc/feature_support", "applications/nrf_audio/doc/feature_support"),
    ("applications/nrf5340_audio/doc/firmware_architecture", "applications/nrf_audio/doc/firmware_architecture"),
    ("applications/nrf5340_audio/doc/requirements", "applications/nrf_audio/doc/requirements"),
    ("applications/nrf5340_audio/doc/user_interface", "applications/nrf_audio/doc/user_interface"),
    ("applications/nrf5340_audio/broadcast_sink/README", "applications/nrf_audio/broadcast_sink/README"),
    ("applications/nrf5340_audio/broadcast_source/README", "applications/nrf_audio/broadcast_source/README"),
    ("applications/nrf5340_audio/unicast_client/README", "applications/nrf_audio/unicast_client/README"),
    ("applications/nrf5340_audio/unicast_server/README", "applications/nrf_audio/unicast_server/README"),
    ("applications/sdp/gpio/README", "applications/hpf/gpio/README"), #High-Performance Framework applications
    ("applications/matter_bridge/README", "releases_and_maturity/migration/migration_ncs_matter"), # Matter bridge application (page removed)
    ("applications/matter_weather_station/README", "releases_and_maturity/migration/migration_ncs_matter"), # Matter weather station application (page removed)
    ("samples/samples_bl", "samples/bl"), # Bluetooth samples (landing)
    ("samples/bluetooth/connection_event_trigger/README", "samples/bluetooth/event_trigger/README"),
    ("samples/bluetooth/broadcast_config_tool/README", "samples/bluetooth/nrf_auraconfig/README"),
    ("samples/bluetooth/central_and_peripheral_hr/README", "samples/bluetooth/central_and_peripheral_hrs/README"), # Renamed the folders to better match the sample names
    ("samples/bluetooth/channel_sounding_ras_initiator/README", "samples/bluetooth/channel_sounding/ras_initiator/README"), # New folder structure for channel sounding samples
    ("samples/bluetooth/channel_sounding_ras_reflector/README", "samples/bluetooth/channel_sounding/ras_reflector/README"), # New folder structure for channel sounding samples
    ("samples/cellular/ciphersuites/README","samples/cellular/tls_ciphersuites/README"),
    ("samples/cellular/nrf_provisioning/README", "samples/cellular/nrf_device_provisioning/README"),
    ("samples/samples_nrf9160", "samples/cellular"), # Cellular samples (landing)
    ("samples/samples_crypto", "samples/crypto"), # Cryptography samples (landing)
    ("samples/samples_gazell", "samples/gazell"), # Gazell samples (landing)
    ("samples/samples_matter", "releases_and_maturity/migration/migration_ncs_matter"), # Matter samples (landing)
    ("samples/matter/matter_debug_snippet", "releases_and_maturity/migration/migration_ncs_matter"), # Matter debug snippet (page removed)
    ("samples/matter/matter_diagnostic_logs_snippet", "releases_and_maturity/migration/migration_ncs_matter"), # Matter diagnostic logs snippet (page removed)
    ("samples/matter/matter_snippets", "releases_and_maturity/migration/migration_ncs_matter"), # Matter snippets (page removed)
    ("samples/samples_nfc", "samples/nfc"), # NFC samples (landing)
    ("samples/samples_nrf5340", "samples/nrf5340"), # nRF5340 samples (landing)
    ("samples/samples_thread", "samples/thread"), # Thread samples (landing)
    ("samples/samples_tfm", "samples/tfm"), # Trusted Firmware-M (TF-M) samples (landing)
    ("samples/samples_wifi", "samples/wifi"), # Wi-Fi samples (landing)
    ("samples/wifi/sr_coex/README", "samples/wifi/ble_coex/README"), # Wi-Fi: Bluetooth LE coexistence
    ("samples/samples_zigbee", "samples/zigbee"), # Zigbee samples (landing)
    ("samples/samples_other", "samples/other"), # Other samples (landing)
    ("samples/pmic/native/npm1300_fuel_gauge/README", "samples/pmic/native/npm13xx_fuel_gauge/README"),
    ("samples/pmic/native/npm1300_one_button/README", "samples/pmic/native/npm13xx_one_button/README"),
    ("samples/nrf5340/empty_network_core/README", "samples/basic/empty/README"),
    ("samples/nrf_compress/mcuboot_update/README", "samples/dfu/compressed_update/README"),
    ("samples/zephyr/smp_svr_mini_boot/README", "samples/dfu/smp_svr_mini_boot/README"), # MCUboot minimal SMP server sample
    ("peripherals_drivers", "drivers/peripheral_drivers/index"), # Peripheral drivers (landing)
    ("peripherals_drivers/spim", "drivers/peripheral_drivers/spim"), # SPIM
    ("peripherals_drivers/spim_zephyr_spi", "drivers/peripheral_drivers/spim_zephyr_spi"), # SPIM Zephyr SPI driver
    ("peripherals_drivers/spim_zephyr_spi_rtio", "drivers/peripheral_drivers/spim_zephyr_spi_rtio"), # SPIM Zephyr RTIO driver
    ("drivers/uart", "drivers/peripheral_drivers/uart"), # UART/UARTE driver
    ("peripherals_custom_drivers", "drivers/peripheral_custom_drivers/index"), # Peripheral custom drivers (landing)
    ("peripherals_custom_drivers/pulse_meas", "drivers/peripheral_custom_drivers/pulse_meas"), # Pulse width measurement driver
    ("drivers/ppi_seq", "drivers/peripheral_custom_drivers/ppi_seq"), # PPI Sequencer
    ("drivers/ppi_seq_i2c_spi", "drivers/peripheral_custom_drivers/ppi_seq_i2c_spi"), # PPI Sequencer for I2C/SPI
    ("drivers/bh1749", "drivers/other_drivers/bh1749"), # BH1749 sensor driver
    ("drivers/bme68x_iaq", "drivers/other_drivers/bme68x_iaq"), # BME68X IAQ driver
    ("drivers/entropy_cc3xx", "drivers/other_drivers/entropy_cc3xx"), # CC3XX entropy driver
    ("drivers/eth_rtt", "drivers/other_drivers/eth_rtt"), # Ethernet over RTT driver
    ("drivers/hw_cc3xx", "drivers/other_drivers/hw_cc3xx"), # CC3XX hardware driver
    ("drivers/mspi_sqspi", "drivers/other_drivers/mspi_sqspi"), # sQSPI MSPI shim driver
    ("drivers/nrf71_sr_coex", "drivers/other_drivers/nrf71_sr_coex"), # nRF71 short-range coexistence driver
    ("drivers/paw3212", "drivers/other_drivers/paw3212"), # PAW3212 sensor driver
    ("drivers/pmw3360", "drivers/other_drivers/pmw3360"), # PMW3360 sensor driver
    ("drivers/sensor_sim", "drivers/other_drivers/sensor_sim"), # Sensor simulator
    ("drivers/sensor_stub", "drivers/other_drivers/sensor_stub"), # Sensor stub
    ("drivers/uart_ipc", "drivers/other_drivers/uart_ipc"), # IPC UART driver
    ("drivers/uart_nrf_sw_lpuart", "drivers/other_drivers/uart_nrf_sw_lpuart"), # Low power UART driver
    ("drivers/wifi", "drivers/other_drivers/wifi"), # Wi-Fi drivers (landing)
    ("drivers/wifi/low_level_api", "drivers/other_drivers/wifi/low_level_api"), # nRF Wi-Fi low-level API
    ("drivers/wifi/nrf70_native", "drivers/other_drivers/wifi/nrf70_native"), # nRF70 Wi-Fi driver
    ("drivers/wifi/nrf70_portable", "drivers/other_drivers/wifi/nrf70_portable"), # nRF70 portable driver
    ("drivers/wifi/nrf71_fw_if", "drivers/other_drivers/wifi/nrf71_fw_if"), # nRF71 Wi-Fi driver
    ("libraries/bluetooth_services/index", "libraries/bluetooth/index"), # Changed the folder name libraries/bluetooth_services to libraries/bluetooth to better match the include folder structure
    ("libraries/bluetooth_services/adv_prov", "libraries/bluetooth/adv_prov"),
    ("libraries/bluetooth_services/conn_ctx", "libraries/bluetooth/conn_ctx"),
    ("libraries/bluetooth_services/enocean", "libraries/bluetooth/enocean"),
    ("libraries/bluetooth_services/gatt_dm", "libraries/bluetooth/gatt_dm"),
    ("libraries/bluetooth_services/gatt_pool", "libraries/bluetooth/gatt_pool"),
    ("libraries/bluetooth_services/mesh", "libraries/bluetooth/mesh"),
    ("libraries/bluetooth_services/mesh/model_types", "libraries/bluetooth/mesh/model_types"),
    ("libraries/bluetooth_services/mesh/gen_onoff", "libraries/bluetooth/mesh/gen_onoff"),
    ("libraries/bluetooth_services/mesh/gen_onoff_srv", "libraries/bluetooth/mesh/gen_onoff_srv"),
    ("libraries/bluetooth_services/mesh/gen_onoff_cli", "libraries/bluetooth/mesh/gen_onoff_cli"),
    ("libraries/bluetooth_services/mesh/gen_lvl", "libraries/bluetooth/mesh/gen_lvl"),
    ("libraries/bluetooth_services/mesh/gen_lvl_srv", "libraries/bluetooth/mesh/gen_lvl_srv"),
    ("libraries/bluetooth_services/mesh/gen_lvl_cli", "libraries/bluetooth/mesh/gen_lvl_cli"),
    ("libraries/bluetooth_services/mesh/gen_dtt", "libraries/bluetooth/mesh/gen_dtt"),
    ("libraries/bluetooth_services/mesh/gen_dtt_srv", "libraries/bluetooth/mesh/gen_dtt_srv"),
    ("libraries/bluetooth_services/mesh/gen_dtt_cli", "libraries/bluetooth/mesh/gen_dtt_cli"),
    ("libraries/bluetooth_services/mesh/gen_ponoff", "libraries/bluetooth/mesh/gen_ponoff"),
    ("libraries/bluetooth_services/mesh/gen_ponoff_srv", "libraries/bluetooth/mesh/gen_ponoff_srv"),
    ("libraries/bluetooth_services/mesh/gen_ponoff_cli", "libraries/bluetooth/mesh/gen_ponoff_cli"),
    ("libraries/bluetooth_services/mesh/gen_plvl", "libraries/bluetooth/mesh/gen_plvl"),
    ("libraries/bluetooth_services/mesh/gen_plvl_srv", "libraries/bluetooth/mesh/gen_plvl_srv"),
    ("libraries/bluetooth_services/mesh/gen_plvl_cli", "libraries/bluetooth/mesh/gen_plvl_cli"),
    ("libraries/bluetooth_services/mesh/gen_battery", "libraries/bluetooth/mesh/gen_battery"),
    ("libraries/bluetooth_services/mesh/gen_battery_srv", "libraries/bluetooth/mesh/gen_battery_srv"),
    ("libraries/bluetooth_services/mesh/gen_battery_cli", "libraries/bluetooth/mesh/gen_battery_cli"),
    ("libraries/bluetooth_services/mesh/gen_loc", "libraries/bluetooth/mesh/gen_loc"),
    ("libraries/bluetooth_services/mesh/gen_loc_srv", "libraries/bluetooth/mesh/gen_loc_srv"),
    ("libraries/bluetooth_services/mesh/gen_loc_cli", "libraries/bluetooth/mesh/gen_loc_cli"),
    ("libraries/bluetooth_services/mesh/gen_prop", "libraries/bluetooth/mesh/gen_prop"),
    ("libraries/bluetooth_services/mesh/gen_prop_srv", "libraries/bluetooth/mesh/gen_prop_srv"),
    ("libraries/bluetooth_services/mesh/gen_prop_cli", "libraries/bluetooth/mesh/gen_prop_cli"),
    ("libraries/bluetooth_services/mesh/lightness", "libraries/bluetooth/mesh/lightness"),
    ("libraries/bluetooth_services/mesh/lightness_srv", "libraries/bluetooth/mesh/lightness_srv"),
    ("libraries/bluetooth_services/mesh/lightness_cli", "libraries/bluetooth/mesh/lightness_cli"),
    ("libraries/bluetooth_services/mesh/light_ctrl", "libraries/bluetooth/mesh/light_ctrl"),
    ("libraries/bluetooth_services/mesh/light_ctrl_srv", "libraries/bluetooth/mesh/light_ctrl_srv"),
    ("libraries/bluetooth_services/mesh/light_ctrl_cli", "libraries/bluetooth/mesh/light_ctrl_cli"),
    ("libraries/bluetooth_services/mesh/light_ctrl_reg", "libraries/bluetooth/mesh/light_ctrl_reg"),
    ("libraries/bluetooth_services/mesh/light_ctrl_reg_spec", "libraries/bluetooth/mesh/light_ctrl_reg_spec"),
    ("libraries/bluetooth_services/mesh/light_ctl", "libraries/bluetooth/mesh/light_ctl"),
    ("libraries/bluetooth_services/mesh/light_ctl_cli", "libraries/bluetooth/mesh/light_ctl_cli"),
    ("libraries/bluetooth_services/mesh/light_ctl_srv", "libraries/bluetooth/mesh/light_ctl_srv"),
    ("libraries/bluetooth_services/mesh/light_temp_srv", "libraries/bluetooth/mesh/light_temp_srv"),
    ("libraries/bluetooth_services/mesh/light_xyl", "libraries/bluetooth/mesh/light_xyl"),
    ("libraries/bluetooth_services/mesh/light_xyl_cli", "libraries/bluetooth/mesh/light_xyl_cli"),
    ("libraries/bluetooth_services/mesh/light_xyl_srv", "libraries/bluetooth/mesh/light_xyl_srv"),
    ("libraries/bluetooth_services/mesh/light_hsl", "libraries/bluetooth/mesh/light_hsl"),
    ("libraries/bluetooth_services/mesh/light_hsl_cli", "libraries/bluetooth/mesh/light_hsl_cli"),
    ("libraries/bluetooth_services/mesh/light_hsl_srv", "libraries/bluetooth/mesh/light_hsl_srv"),
    ("libraries/bluetooth_services/mesh/light_hue_srv", "libraries/bluetooth/mesh/light_hue_srv"),
    ("libraries/bluetooth_services/mesh/light_sat_srv", "libraries/bluetooth/mesh/light_sat_srv"),
    ("libraries/bluetooth_services/mesh/sensor_models", "libraries/bluetooth/mesh/sensor_models"),
    ("libraries/bluetooth_services/mesh/sensor_srv", "libraries/bluetooth/mesh/sensor_srv"),
    ("libraries/bluetooth_services/mesh/sensor_cli", "libraries/bluetooth/mesh/sensor_cli"),
    ("libraries/bluetooth_services/mesh/time", "libraries/bluetooth/mesh/time"),
    ("libraries/bluetooth_services/mesh/time_tai", "libraries/bluetooth/mesh/time_tai"),
    ("libraries/bluetooth_services/mesh/time_srv", "libraries/bluetooth/mesh/time_srv"),
    ("libraries/bluetooth_services/mesh/time_cli", "libraries/bluetooth/mesh/time_cli"),
    ("libraries/bluetooth_services/mesh/scene", "libraries/bluetooth/mesh/scene"),
    ("libraries/bluetooth_services/mesh/scene_srv", "libraries/bluetooth/mesh/scene_srv"),
    ("libraries/bluetooth_services/mesh/scene_cli", "libraries/bluetooth/mesh/scene_cli"),
    ("libraries/bluetooth_services/mesh/scheduler", "libraries/bluetooth/mesh/scheduler"),
    ("libraries/bluetooth_services/mesh/scheduler_srv", "libraries/bluetooth/mesh/scheduler_srv"),
    ("libraries/bluetooth_services/mesh/scheduler_cli", "libraries/bluetooth/mesh/scheduler_cli"),
    ("libraries/bluetooth_services/mesh/vnd/silvair_enocean_srv", "libraries/bluetooth/mesh/vnd/silvair_enocean_srv"),
    ("libraries/bluetooth_services/mesh/vnd/le_pair_resp", "libraries/bluetooth/mesh/vnd/le_pair_resp"),
    ("libraries/bluetooth_services/mesh/models", "libraries/bluetooth/mesh/models"),
    ("libraries/bluetooth_services/mesh/properties", "libraries/bluetooth/mesh/properties"),
    ("libraries/bluetooth_services/mesh/dk_prov", "libraries/bluetooth/mesh/dk_prov"),
    ("libraries/bluetooth_services/mesh/sensor", "libraries/bluetooth/mesh/sensor"),
    ("libraries/bluetooth_services/mesh/sensor_types", "libraries/bluetooth/mesh/sensor_types"),
    ("libraries/bluetooth_services/radio_notification_conn_cb", "libraries/bluetooth/radio_notification_conn_cb"),
    ("libraries/bluetooth_services/rpc", "libraries/bluetooth/rpc"),
    ("libraries/bluetooth_services/scan", "libraries/bluetooth/scan"),
    ("libraries/bluetooth_services/services/ams_client", "libraries/bluetooth/services/ams_client"),
    ("libraries/bluetooth_services/services/ancs_client", "libraries/bluetooth/services/ancs_client"),
    ("libraries/bluetooth_services/services/bas_client", "libraries/bluetooth/services/bas_client"),
    ("libraries/bluetooth_services/services/bms", "libraries/bluetooth/services/bms"),
    ("libraries/bluetooth_services/services/cgms", "libraries/bluetooth/services/cgms"),
    ("libraries/bluetooth_services/services/cts_client", "libraries/bluetooth/services/cts_client"),
    ("libraries/bluetooth_services/services/ddfs", "libraries/bluetooth/services/ddfs"),
    ("libraries/bluetooth_services/services/dfu_smp", "libraries/bluetooth/services/dfu_smp"),
    ("libraries/bluetooth_services/services/fast_pair", "libraries/bluetooth/fast_pair/core"),
    ("libraries/bluetooth/services/fast_pair", "libraries/bluetooth/fast_pair/core"),
    ("libraries/bluetooth/services/fast_pair/index", "libraries/bluetooth/fast_pair/index"),
    ("libraries/bluetooth/services/fast_pair/core", "libraries/bluetooth/fast_pair/core"),
    ("libraries/bluetooth/services/fast_pair/adv_manager", "libraries/bluetooth/fast_pair/adv_manager"),
    ("libraries/bluetooth_services/services/gattp", "libraries/bluetooth/services/gattp"),
    ("libraries/bluetooth_services/services/hids", "libraries/bluetooth/services/hids"),
    ("libraries/bluetooth_services/services/hogp", "libraries/bluetooth/services/hogp"),
    ("libraries/bluetooth_services/services/hrs_client", "libraries/bluetooth/services/hrs_client"),
    ("libraries/bluetooth_services/services/latency", "libraries/bluetooth/services/latency"),
    ("libraries/bluetooth_services/services/latency_client", "libraries/bluetooth/services/latency_client"),
    ("libraries/bluetooth_services/services/lbs", "libraries/bluetooth/services/lbs"),
    ("libraries/bluetooth_services/services/mds", "libraries/bluetooth/services/mds"),
    ("libraries/bluetooth_services/services/nsms", "libraries/bluetooth/services/nsms"),
    ("libraries/bluetooth_services/services/nus", "libraries/bluetooth/services/nus"),
    ("libraries/bluetooth_services/services/nus_client", "libraries/bluetooth/services/nus_client"),
    ("libraries/bluetooth_services/services/rscs", "libraries/bluetooth/services/rscs"),
    ("libraries/bluetooth_services/services/throughput", "libraries/bluetooth/services/throughput"),
    ("libraries/bluetooth_services/services/wifi_prov", "libraries/bluetooth/services/wifi_prov_ble"),
    ("libraries/bluetooth/services/wifi_prov", "libraries/bluetooth/services/wifi_prov_ble"),
    ("libraries/networking/nrf_cloud_agps", "libraries/networking/nrf_cloud_agnss"), # nRF Cloud A-GNSS
    ("libraries/networking/nrf_cloud_credentials_keygen", "libraries/networking/nrf_cloud"), # nRF Cloud on-device key generation (merged into nRF Cloud)
    ("libraries/bootloader/index", "libraries/security/bootloader/index"), # Bootloader libraries (landing)
    ("libraries/bootloader/bl_crypto", "libraries/security/bootloader/bl_crypto"), # Bootloader crypto
    ("libraries/bootloader/bl_storage", "libraries/security/bootloader/bl_storage"), # Bootloader storage
    ("libraries/bootloader/bl_validation", "libraries/security/bootloader/bl_validation"), # Bootloader firmware validation
    ("libraries/others/flash_patch", "libraries/security/bootloader/flash_patch"), # Flash patch
    ("libraries/others/fprotect", "libraries/security/bootloader/fprotect"), # Hardware flash write protection
    ("libraries/others/fw_info", "libraries/security/bootloader/fw_info"), # Firmware information
    ("libraries/nrf_security/index", "libraries/security/nrf_security"), # nRF Security (landing page in Security libraries)
    ("libraries/security/nrf_security/index", "libraries/security/nrf_security"), # nRF Security (legacy index path)
    ("libraries/nrf_security/doc/configuration", "libraries/security/nrf_security"), # Configuration (merged into landing page)
    ("libraries/security/nrf_security/doc/configuration", "libraries/security/nrf_security"),
    ("libraries/nrf_security/doc/driver_config", "security/crypto/driver_config"), # Feature configurations and driver support (moved to security/crypto for v3.1.0)
    ("libraries/security/nrf_security/doc/driver_config", "security/crypto/driver_config"),
    ("libraries/nrf_security/doc/mbed_tls_header", "libraries/security/nrf_security"), # User-provided Mbed TLS configuration header (removed in v3.1.0)
    ("libraries/security/nrf_security/doc/mbed_tls_header", "libraries/security/nrf_security"), # User-provided Mbed TLS configuration header (removed in v3.1.0)
    ("libraries/nrf_security/doc/backend_config", "libraries/security/nrf_security"), # Legacy crypto configuration page removed
    ("libraries/security/nrf_security/doc/backend_config", "libraries/security/nrf_security"), # Legacy crypto configuration page removed
    ("libraries/tfm/index", "libraries/security/tfm/index"), # TF-M libraries (landing)
    ("libraries/tfm/tfm_ioctl_api", "libraries/security/tfm/tfm_ioctl_api"), # TF-M input/output control (IOCTL)
    ("libraries/nrf_rpc/nrf_rpc_dev_info", "libraries/nrf_rpc/nrf_rpc_utils"), # Moved nRF RPC device information to nRF RPC utility commands library (v3.1.0)
    ("libraries/others/fatal_error", "libraries/security/fatal_error"), # Fatal error handler
    ("libraries/others/hw_unique_key", "libraries/security/hw_unique_key"), # Hardware unique key
    ("libraries/others/identity_key", "libraries/security/identity_key"), # Identity key
    ("ecosystems_integrations", "integrations"), # Integrations (landing)
    ("ug_bt_fast_pair", "external_comp/bt_fast_pair/index"), # Google Fast Pair integration
    ("external_comp/bt_fast_pair", "external_comp/bt_fast_pair/index"),
    ("ug_memfault", "external_comp/memfault"), # Memfault integration
    ("ug_nrf_cloud", "external_comp/nrf_cloud"), # Using nRF Cloud with the nRF Connect SDK
    ("ug_dev_model", "dev_model_and_contributions"), # Development model and contributions (landing)
    ("dev_model", "dev_model_and_contributions"),
    ("releases_and_maturity/dev_model", "dev_model_and_contributions"),
    ("dm_code_base", "dev_model_and_contributions/code_base"), # nRF Connect SDK code base
    ("developing/code_base", "dev_model_and_contributions/code_base"),
    ("releases_and_maturity/developing/code_base", "dev_model_and_contributions/code_base"),
    ("dm_managing_code", "dev_model_and_contributions/managing_code"), # Managing the code base
    ("developing/managing_code", "dev_model_and_contributions/managing_code"),
    ("releases_and_maturity/developing/managing_code", "dev_model_and_contributions/managing_code"),
    ("dm_adding_code", "dev_model_and_contributions/adding_code"), # Adding your own code
    ("developing/adding_code", "dev_model_and_contributions/adding_code"),
    ("releases_and_maturity/developing/adding_code", "dev_model_and_contributions/adding_code"),
    ("dm_ncs_distro", "dev_model_and_contributions/ncs_distro"), # Redistributing the nRF Connect SDK
    ("developing/ncs_distro", "dev_model_and_contributions/ncs_distro"),
    ("releases_and_maturity/developing/ncs_distro", "dev_model_and_contributions/ncs_distro"),
    ("documentation", "dev_model_and_contributions/documentation"), # nRF Connect SDK documentation
    ("doc_structure", "dev_model_and_contributions/documentation/structure"), # Documentation structure
    ("documentation/structure", "dev_model_and_contributions/documentation/structure"),
    ("doc_build_process", "dev_model_and_contributions/documentation/doc_build_process"), # Documentation build process
    ("documentation/build_process", "dev_model_and_contributions/documentation/doc_build_process"),
    ("doc_build", "dev_model_and_contributions/documentation/build"), # Building the nRF Connect SDK documentation
    ("documentation/build", "dev_model_and_contributions/documentation/build"),
    ("doc_styleguide", "dev_model_and_contributions/documentation/styleguide"), # Documentation guidelines
    ("documentation/styleguide", "dev_model_and_contributions/documentation/styleguide"),
    ("doc_templates", "dev_model_and_contributions/documentation/templates"), # Documentation templates (landing)
    ("documentation/templates", "dev_model_and_contributions/documentation/templates"),
    ("release_notes", "releases_and_maturity/release_notes"), # Release notes (landing)
    ("migration/migration_guide_1.x_to_2.x", "releases_and_maturity/migration/migration_guide_1.x_to_2.x"), # Migration notes for nRF Connect SDK v2.0.0
    ("software_maturity", "releases_and_maturity/software_maturity"), # Software maturity
    ("known_issues", "releases_and_maturity/known_issues"), # Known issues
    ("releases_and_maturity/glossary", "glossary"), # Glossary
    # 54H new links
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_nrf7002ek", "app_dev/device_guides/nrf54h/index"), # Working with the nRF54H20 DK and the nRF7002 EK (removed)
    ("device_guides/nrf54h", "app_dev/device_guides/nrf54h/index"), # Developing with nRF54H Series
    ("app_dev/device_guides/nrf54h", "app_dev/device_guides/nrf54h/index"),  # Developing with nRF54H Series
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_app_samples", "samples"), # nRF54H20 applications and samples (orphaned as of 2.7.0)
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_app_samples", "samples"), # nRF54H20 applications and samples (orphaned as of 2.7.0)
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture"), # Architecture of nRF54H20 (landing)
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_boot", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_boot"), # nRF54H20 Boot Sequence
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_clockman", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_clockman"), # nRF54H20 clock management
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_cpu", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_cpu"), # nRF54H20 Domains
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_ipc", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_ipc"), # Interprocessor Communication in nRF54H20
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_lifecycle", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_lifecycle"), # nRF54H20 lifecycle states
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_memory", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_memory"), # nRF54H20 Memory Layout
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_pm", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_pm"), # nRF54H20 Power Management
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_reset", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_reset"), # nRF54H20 Reset
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_configuration", "app_dev/device_guides/nrf54h/ug_nrf54h20_configuration"), # Configuring the nRF54H20 DK
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_custom_pcb", "app_dev/device_guides/nrf54h/ug_nrf54h20_custom_pcb"), # Configuring your application for a custom PCB
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_debugging", "app_dev/device_guides/nrf54h/ug_nrf54h20_debugging"), # nRF54H20 debugging
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_flpr", "app_dev/device_guides/nrf54h/ug_nrf54h20_flpr"), # nRF54H20 SoC FLPR guide
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_gs", "app_dev/device_guides/nrf54h/ug_nrf54h20_gs"), # Getting started with the nRF54H20 DK
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_logging", "app_dev/device_guides/nrf54h/ug_nrf54h20_logging"), # nRF54H20 logging (orphaned as of 2.7.0)
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_nrf7002ek", "app_dev/device_guides/nrf54h/index"), # Working with the nRF54H20 DK and the nRF7002 EK (orphaned as of 2.7.0)
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_components", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT components
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_customize_dfu", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # How to customize the SUIT DFU process
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_customize_qsg", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Customize SUIT DFU quick start guide
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_device_config", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT device configuration
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_dfu", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Device Firmware Update using SUIT (landing)
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_external_memory", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Firmware upgrade with external memory
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_fetch", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # How to fetch payloads
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_hierarchical_manifests", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Hierarchical manifests
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_intro", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Introduction to SUIT
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_manifest_overview", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT manifest overview
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_push", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT push
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_recovery", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT recovery
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_sdfw_sdrfw_update", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT SoC binaries update
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_smp", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT SMP protocol
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_soc_binaries", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT SoC binaries
    ("app_dev/device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_compare_other_dfu", "app_dev/bootloaders_dfu/index"), # DFU and bootloader comparison (removed after 2.7.0) > Bootloaders and DFU (landing)
    ("app_dev/device_guides/working_with_nrf/nrf54h", "app_dev/device_guides/nrf54h/index"), # nRF54H index
    # 54H legacy links
    ("device_guides/nrf54h", "app_dev/device_guides/nrf54h"), # Developing with nRF54H Series
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_gs",  "app_dev/device_guides/nrf54h/ug_nrf54h20_gs"), # Getting started with the nRF54H20 DK
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_app_samples", "samples"), # nRF54H20 applications and samples (orphaned as of 2.7.0)
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture"), # Architecture of nRF54H20 (landing)
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_cpu", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_cpu"), # nRF54H20 Domains
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_memory", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_memory"), # nRF54H20 Memory Layout
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_ipc", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_ipc"), # Interprocessor Communication in nRF54H20
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_boot", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_boot"), # nRF54H20 Boot Sequence
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_architecture_lifecycle", "app_dev/device_guides/nrf54h/ug_nrf54h20_architecture_lifecycle"), # nRF54H20 lifecycle states
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_configuration", "app_dev/device_guides/nrf54h/ug_nrf54h20_configuration"), # Configuring the nRF54H20 DK
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_logging", "app_dev/device_guides/nrf54h/ug_nrf54h20_logging"), # nRF54H20 logging (orphaned as of 2.7.0)
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_nrf7002ek", "app_dev/device_guides/nrf54h/index"), # Working with the nRF54H20 DK and the nRF7002 EK (orphaned as of 2.7.0)
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_dfu", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Device Firmware Update using SUIT (landing)
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_intro", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Introduction to SUIT
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_manifest_overview", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT manifest overview
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_customize_qsg", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Customize SUIT DFU quick start guide
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_customize_dfu", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # How to customize the SUIT DFU process
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_fetch", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # How to fetch payloads
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_external_memory", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Firmware upgrade with external memory
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_components", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT components
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_hierarchical_manifests", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Hierarchical manifests
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_suit_compare_other_dfu", "app_dev/bootloaders_dfu/index"), # DFU and bootloader comparison (removed after 2.7.0) > Bootloaders and DFU (landing)
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_debugging", "app_dev/device_guides/nrf54h/ug_nrf54h20_debugging"), # nRF54H20 debugging
    ("device_guides/working_with_nrf/nrf54h/ug_nrf54h20_custom_pcb", "app_dev/device_guides/nrf54h/ug_nrf54h20_custom_pcb"), # Configuring your application for a custom PCB
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_components", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT components
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_customize_dfu", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # How to customize the SUIT DFU process
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_customize_qsg", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Customize SUIT DFU quick start guide
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_device_config", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT device configuration
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_dfu", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Device Firmware Update using SUIT (landing)
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_external_memory", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Firmware upgrade with external memory
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_fetch", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # How to fetch payloads
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_hierarchical_manifests", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Hierarchical manifests
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_intro", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # Introduction to SUIT
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_manifest_overview", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT manifest overview
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_push", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT push
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_recovery", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT recovery
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_sdfw_sdrfw_update", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT SoC binaries update
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_smp", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT SMP protocol
    ("app_dev/device_guides/nrf54h/ug_nrf54h20_suit_soc_binaries", "app_dev/device_guides/nrf54h/ug_nrf54h20_ironside"), # SUIT SoC binaries
)
