#!/usr/bin/env python3
#
# Copyright (c) 2018 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

"""
Script to build and program the nRF Audio project to multiple devices
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from colorama import Fore, Style
from nrf5340_audio_dk_devices import (
    AudioDevice,
    BuildConf,
    Core,
    DeviceConf,
    Location,
    SelectFlags,
    Transport,
)
from prettytable import PrettyTable
from program import program_threads_run

BUILDPROG_FOLDER = Path(__file__).resolve().parent
NRF_AUDIO_FOLDER = (BUILDPROG_FOLDER / "../..").resolve()
NRF_FOLDER = (BUILDPROG_FOLDER / "../../../..").resolve()
if os.getenv("AUDIO_KIT_SERIAL_NUMBERS_JSON") is None:
    AUDIO_KIT_SERIAL_NUMBERS_JSON = BUILDPROG_FOLDER / "nrf5340_audio_dk_devices.json"
else:
    AUDIO_KIT_SERIAL_NUMBERS_JSON = Path(
        os.getenv("AUDIO_KIT_SERIAL_NUMBERS_JSON"))
TARGET_BOARD_NRF5340_AUDIO_DK_APP_NAME = "nrf5340_audio_dk/nrf5340/cpuapp"

TARGET_AUDIO_FOLDER = NRF_AUDIO_FOLDER
TARGET_AUDIO_BUILD_FOLDER = TARGET_AUDIO_FOLDER / "tools/build"

UNICAST_SERVER_OVERLAY = NRF_AUDIO_FOLDER / "unicast_server/overlay-unicast_server.conf"
UNICAST_CLIENT_OVERLAY = NRF_AUDIO_FOLDER / "unicast_client/overlay-unicast_client.conf"
BROADCAST_SINK_OVERLAY = NRF_AUDIO_FOLDER / "broadcast_sink/overlay-broadcast_sink.conf"
BROADCAST_SOURCE_OVERLAY = NRF_AUDIO_FOLDER / "broadcast_source/overlay-broadcast_source.conf"

DEFAULT_SIRK = "NRF5340_TWS_DEMO"

ALT_BROADCAST_NAME_SUFFIX = "_ALT"
MAX_USER_NAME_LEN = 248 -len(ALT_BROADCAST_NAME_SUFFIX) -len('\0')


def __custom_bt_name_check(name):
    if not name or not name.strip():
        raise argparse.ArgumentTypeError("Custom Bluetooth device name cannot be blank")
    if len(name) > MAX_USER_NAME_LEN:
        raise argparse.ArgumentTypeError(f"Custom Bluetooth device name cannot be longer than {MAX_USER_NAME_LEN} characters")
    return name


def __print_add_color(status):
    if status == SelectFlags.FAIL:
        return Fore.RED + status.value + Style.RESET_ALL
    elif status == SelectFlags.DONE:
        return Fore.GREEN + status.value + Style.RESET_ALL
    return status.value


def __print_dev_conf(device_list):
    """Print settings in a formatted manner"""
    table = PrettyTable()
    table.field_names = [
        "snr",
        "snr conn",
        "device",
        "only reboot",
        "core app programmed",
        "core net programmed",
        "location",
    ]

    for device in device_list:
        if device.nrf5340_audio_dk_dev.value == AudioDevice.headset:
            loc_names = str([loc.name for loc in device.location])
            loc_names = loc_names.replace("[", "").replace("]", "").replace("'", "")
        else:
            loc_names = "NA"

        row = []
        row.append(device.nrf5340_audio_dk_snr)
        color = Fore.GREEN if device.snr_connected else Fore.YELLOW
        row.append(color + str(device.snr_connected) + Style.RESET_ALL)
        row.append(device.nrf5340_audio_dk_dev.value)
        row.append(__print_add_color(device.only_reboot))
        row.append(__print_add_color(device.core_app_programmed))
        row.append(__print_add_color(device.core_net_programmed))
        row.append(loc_names)

        table.add_row(row)
    print(table)


def __sirk_is_valid(sirk):
    if sirk == DEFAULT_SIRK:
        raise ValueError("Default SIRK is not allowed. Please set a custom SIRK in the JSON file.")

    if len(sirk) != 16:
        raise ValueError("SIRK must be 16 characters long")

    return True


def __build_cmd_get(core: Core, device: AudioDevice, options, sirk=""):

    build_cmd = (f"west build {TARGET_AUDIO_FOLDER} "
                 f"-b {TARGET_BOARD_NRF5340_AUDIO_DK_APP_NAME} "
                 f"--sysbuild")

    if core == Core.app:
        build_cmd += " --domain nrf_audio"
    elif core == Core.net:
        build_cmd += " --domain ipc_radio"
    else:
        raise Exception("Invalid core!")

    device_flag = ""

    if options.nrf21540:
        device_flag += " -Dnrf_audio_SHIELD=nrf21540ek"
        device_flag += " -Dipc_radio_SHIELD=nrf21540ek"
    if options.custom_bt_name is not None:
        device_flag += " -DCONFIG_BT_DEVICE_NAME=\\\"" + options.custom_bt_name + "\\\""
        device_flag += " -DCONFIG_NRF_AUDIO_BROADCAST_NAME=\\\"" + options.custom_bt_name + "\\\""
        device_flag += " -DCONFIG_NRF_AUDIO_BROADCAST_NAME_ALT=\\\"" + options.custom_bt_name + ALT_BROADCAST_NAME_SUFFIX + "\\\""
    if options.transport == Transport.broadcast.name:
        if device == AudioDevice.headset:
            overlay_flag = f" -DEXTRA_CONF_FILE={BROADCAST_SINK_OVERLAY}"

            if __sirk_is_valid(sirk):
                device_flag += " -DCONFIG_NRF_AUDIO_SET_IDENTITY_RESOLVING_KEY=\\\"" + sirk + "\\\""
        else:
            overlay_flag = f" -DEXTRA_CONF_FILE={BROADCAST_SOURCE_OVERLAY}"
    else:
        if device == AudioDevice.headset:
            overlay_flag = f" -DEXTRA_CONF_FILE={UNICAST_SERVER_OVERLAY}"

            if __sirk_is_valid(sirk):
                device_flag += " -DCONFIG_NRF_AUDIO_SET_IDENTITY_RESOLVING_KEY=\\\"" + sirk + "\\\""
        else:
            overlay_flag = f" -DEXTRA_CONF_FILE={UNICAST_CLIENT_OVERLAY}"

    # Shared by app/net: sysbuild always configures both domains in one
    # top-level build dir regardless of --domain, so app and net builds
    # for the same transport/device must reuse the same dest_folder.
    dest_folder = TARGET_AUDIO_BUILD_FOLDER / options.transport / device

    return build_cmd, dest_folder, device_flag, overlay_flag


def __other_core(core: Core) -> Core:
    return Core.net if core == Core.app else Core.app


def __is_configured(dest_folder) -> bool:
    """True if dest_folder is an actual, fully configured sysbuild root, not
    just an empty or stale (e.g. leftover pre-migration per-core or
    half-configured) directory. domains.yaml is written at the end of the
    sysbuild configure step, so it is missing after a failed configure."""
    return ((dest_folder / "CMakeCache.txt").is_file()
            and (dest_folder / "domains.yaml").is_file())


def __is_partially_configured(dest_folder) -> bool:
    """True if a configure started in dest_folder but never completed."""
    return (dest_folder / "CMakeCache.txt").is_file() and not __is_configured(dest_folder)


def __domain_hex_path(dest_folder, core: Core):
    domain = "nrf_audio" if core == Core.app else "ipc_radio"
    return dest_folder / domain / "zephyr/zephyr.hex"


def __legacy_domain_hex_path(dest_folder, core: Core):
    """Hex location used by the old per-core build folder layout
    (tools/build/{transport}/{device}/{app,net}/...), kept only so an
    upgrade from that layout doesn't silently wipe a still-good build."""
    domain = "nrf_audio" if core == Core.app else "ipc_radio"
    return dest_folder / core.value / domain / "zephyr/zephyr.hex"


def __confirm_pristine_shared_wipe(build_config, dest_folder, requested_cores):
    """dest_folder is shared between app/net. Ask the user before a
    single-core pristine build erases the other core's existing build."""

    other_core = __other_core(build_config.core)

    # If the other core will also be built in this run (e.g. "-c both"),
    # its build will be recreated, so there is no need to warn about erasing it.
    if other_core in requested_cores:
        return False

    other_hex = __domain_hex_path(dest_folder, other_core)
    legacy_other_hex = __legacy_domain_hex_path(dest_folder, other_core)

    if not other_hex.is_file() and not legacy_other_hex.is_file():
        return False

    existing_other_core_hex = other_hex if other_hex.is_file() else legacy_other_hex

    print(
        f"WARNING: {dest_folder} is shared between the app and net cores.\n"
        f"Pristine-building only the {build_config.core.value} core will "
        f"immediately delete the existing {other_core.value} core build "
        f"({existing_other_core_hex}). If the rebuild fails, that build will need to "
        f"be redone from scratch."
    )
    answer = input("Rebuild BOTH cores instead of losing the existing one? [y/N]: ").strip().lower()

    if answer in ("y", "yes"):
        return True

    raise SystemExit("Aborted: pristine build would have erased the other core's build.")


def __build_module(build_config, options, cleaned_folders, requested_cores, sirk=""):
    build_cmd, dest_folder, device_flag, overlay_flag = __build_cmd_get(
        build_config.core,
        build_config.device,
        options,
        sirk,
    )

    also_build_other_core = False

    # Only wipe (and pass --pristine for) a shared dest_folder once per
    # run, otherwise building "both" would pristine-reconfigure the
    # folder again for the second core, dropping the first core's just
    # applied device/overlay flags and losing its build output.
    if build_config.pristine and dest_folder not in cleaned_folders:
        if dest_folder.exists():
            also_build_other_core = __confirm_pristine_shared_wipe(build_config, dest_folder, requested_cores)
            shutil.rmtree(dest_folder)
        cleaned_folders.add(dest_folder)
        build_cmd += " --pristine"

    # A failed configure leaves CMakeCache.txt behind without domains.yaml.
    # West would then skip configuring and fail with a misleading
    # "domain not found" error, so start over from a clean folder.
    if __is_partially_configured(dest_folder):
        also_build_other_core = __confirm_pristine_shared_wipe(build_config, dest_folder, requested_cores)
        print(f"WARNING: Removing half-configured build folder {dest_folder}")
        shutil.rmtree(dest_folder)

    west_str = f"{build_cmd} -d {dest_folder} "

    # Only add compiler flags if the folder isn't already configured
    # (raw dest_folder.exists() would wrongly skip these for a leftover
    # pre-migration per-core directory, breaking the fresh configure).
    if not __is_configured(dest_folder):
        west_str = west_str + f"-DAPP_DIR={TARGET_AUDIO_FOLDER.as_posix()} "
        west_str = west_str + device_flag + overlay_flag

    print("Run: " + west_str)

    ret_val = os.system(west_str)

    if ret_val:
        raise Exception("cmake error: " + str(ret_val))

    if also_build_other_core:
        other_core_cmd, _, _, _ = __build_cmd_get(
            __other_core(build_config.core),
            build_config.device,
            options,
            sirk,
        )
        # Folder was just configured by the first build above, so no need
        # to re-pass device/overlay flags for this incremental second build.
        other_core_west_str = f"{other_core_cmd} -d {dest_folder} "

        print("Run: " + other_core_west_str)

        ret_val = os.system(other_core_west_str)

        if ret_val:
            raise Exception("cmake error: " + str(ret_val))


def __find_snr():
    """Rebooting or programming requires connected programmer/debugger"""

    stdout = subprocess.check_output("nrfutil device list", shell=True).decode("utf-8")
    snrs = re.findall(r"^\d+$", stdout, re.MULTILINE)

    if not snrs:
        print("No programmer/debugger connected to PC")

    return list(map(int, snrs))


def __populate_hex_paths(dev, options):
    """Poplulate hex paths where relevant"""

    _, temp_dest_folder, _, _ = __build_cmd_get(Core.app, dev.nrf5340_audio_dk_dev, options, dev.sirk)
    dev.hex_path_app = temp_dest_folder / "nrf_audio/zephyr/zephyr.hex"

    _, temp_dest_folder, _, _ = __build_cmd_get(Core.net, dev.nrf5340_audio_dk_dev, options, dev.sirk)
    dev.hex_path_net = temp_dest_folder / "ipc_radio/zephyr/zephyr.hex"


def __finish(device_list):
    """Finish script. Print report"""
    print("build_prog.py finished. Report:")
    __print_dev_conf(device_list)
    exit(0)


def __main():
    parser = argparse.ArgumentParser(
        formatter_class=argparse.RawDescriptionHelpFormatter,
        description=(
            "This script builds and programs the nRF Audio project on Windows and Linux"
        ),
        epilog=("If there exists an environmental variable called \"AUDIO_KIT_SERIAL_NUMBERS_JSON\""
                "which contains the location of a json file,"
                "the program will use this file as a substitute for nrf5340_audio_dk_devices.json"),
        allow_abbrev=False
    )
    parser.add_argument(
        "-r",
        "--only_reboot",
        default=False,
        action="store_true",
        help="Only reboot, no building or programming",
    )
    parser.add_argument(
        "-p",
        "--program",
        default=False,
        action="store_true",
        help="Will program and reboot nRF5340 Audio DK",
    )
    parser.add_argument(
        "-c",
        "--core",
        type=str,
        choices=[i.name for i in Core],
        help="Select which cores to include in build",
    )
    parser.add_argument(
        "--pristine",
        default=False,
        action="store_true",
        help="Will build cleanly"
    )
    parser.add_argument(
        "-d",
        "--device",
        required=("-r" in sys.argv or "--only_reboot" in sys.argv)
        or (
            ("-b" in sys.argv or "--build" in sys.argv)
            and ("both" in sys.argv or "app" in sys.argv)
        ),
        choices=[i.name for i in AudioDevice],
        help=(
            "nRF Audio on the application core can be "
            "built for either ordinary headset "
            "(earbuds/headphone..) use or gateway (USB dongle)"
        ),
    )
    parser.add_argument(
        "-s",
        "--sequential",
        action="store_true",
        dest="sequential_prog",
        default=False,
        help="Run nrfutil sequentially instead of in parallel. This may be required in virtual machines",
    )
    parser.add_argument(
        "-f",
        "--recover_on_fail",
        action="store_true",
        dest="recover_on_fail",
        default=False,
        help="Recover device if programming fails",
    )
    parser.add_argument(
        "--nrf21540",
        action="store_true",
        dest="nrf21540",
        default=False,
        help="Set when using nRF21540 for extra TX power",
    )
    parser.add_argument(
        "-cn",
        "--custom_bt_name",
        type=__custom_bt_name_check,
        dest="custom_bt_name",
        default=None,
        metavar="NAME_PART",
        help="Use custom Bluetooth device and/or broadcast name."
         " NOTE: Updating this requires a pristine build."
         " NOTE: Convenience option,"
         " the correct way is to set the name in the project configuration files.",
    )
    parser.add_argument(
        "-t",
        "--transport",
        required=True,
        choices=[i.name for i in Transport],
        default=Transport.unicast.name,
        help="Select the transport type",
    )

    options = parser.parse_args(args=sys.argv[1:])

    # Post processing for Enums
    if options.core is None:
        cores = []
    elif options.core == "both":
        cores = [Core.app, Core.net]
    else:
        cores = [Core[options.core]]

    if options.device is None:
        devices = []
    elif options.device == "both":
        devices = [AudioDevice.gateway, AudioDevice.headset]
    else:
        devices = [AudioDevice[options.device]]

    options.only_reboot = SelectFlags.TBD if options.only_reboot else SelectFlags.NOT

    boards_snr_connected = __find_snr()
    if not boards_snr_connected:
        print("No snrs connected")

    # Update device list
    # This JSON file should be altered by the developer.
    # Then run git update-index --skip-worktree FILENAME to avoid changes
    # being pushed
    with AUDIO_KIT_SERIAL_NUMBERS_JSON.open() as f:
        json_data = json.load(f)

    # Extract SIRK and devices from the new JSON structure
    if "devices" in json_data:
        dev_arr = json_data["devices"]
        sirk = json_data.get("sirk", "")
    else:
        # Fallback for old format (array at root level)
        dev_arr = json_data
        sirk = DEFAULT_SIRK

    device_list = []
    for dev in dev_arr:
        if AudioDevice[dev["nrf5340_audio_dk_dev"]] == AudioDevice.headset:
            if "channel" in dev:
                print("Using deprecated location format. Convert to using Location enum")
                if dev["channel"] == "left":
                    location = [Location.FRONT_LEFT]
                elif dev["channel"] == "right":
                    location = [Location.FRONT_RIGHT]
                else:
                    print("Invalid location, setting to MONO_AUDIO")
                    location = [Location.MONO_AUDIO]
            elif dev["location"]:
                try:
                    location = [Location[name] for name in dev["location"]]
                except KeyError as e:
                    raise KeyError(f"Invalid location name {e} for headset in JSON file") from e
            else:
                print("No location specified for headset, setting to MONO_AUDIO")
                location = [Location.MONO_AUDIO]
        else:
            if "channel" in dev:
                print("Using deprecated location format. Convert to using Location enum")
            elif "location" in dev:
                if dev["location"] != ['NA'] or dev["location"] == []:
                    print("Location field is only valid for headset devices, setting to NA")
            else:
                raise KeyError("Invalid location name for gateway in JSON file")
            location = []

        device = DeviceConf(
            location=location,
            nrf5340_audio_dk_snr=dev["nrf5340_audio_dk_snr"],
            snr_connected=(dev["nrf5340_audio_dk_snr"] in boards_snr_connected),
            recover_on_fail=options.recover_on_fail,
            nrf5340_audio_dk_dev=AudioDevice[dev["nrf5340_audio_dk_dev"]],
            sirk=sirk,
            cores=cores,
            devices=devices,
            _only_reboot=options.only_reboot,
        )
        device_list.append(device)

    __print_dev_conf(device_list)

    # Initialization step finsihed
    # Reboot step start

    if options.only_reboot == SelectFlags.TBD:
        program_threads_run(device_list, sequential=options.sequential_prog)
        __finish(device_list)

    # Reboot step finished
    # Build step start

    print("Invoking build step")
    build_configs = []

    if AudioDevice.headset in devices:
        for c in cores:
            build_configs.append(
                BuildConf(
                    core=c,
                    device=AudioDevice.headset,
                    pristine=options.pristine,
                )
            )
    if AudioDevice.gateway in devices:
        for c in cores:
            build_configs.append(
                    BuildConf(
                        core=c,
                        device=AudioDevice.gateway,
                        pristine=options.pristine,
                    )
                )

    # Creates a set to keep track of folders that have already been cleaned, will potentially be populated during the build process
    cleaned_folders = set()
    for build_cfg in build_configs:
        __build_module(build_cfg, options, cleaned_folders, cores, sirk)

    # Build step finished
    # Program step start

    if options.program:
        for dev in device_list:
            if dev.snr_connected:
                __populate_hex_paths(dev, options)

        program_threads_run(device_list, sequential=options.sequential_prog)

    # Program step finished

    __finish(device_list)


if __name__ == "__main__":
    __main()
