.. _bt_mesh_dk_prov:

Bluetooth Mesh provisioning handler for Nordic DKs
##################################################

.. contents::
   :local:
   :depth: 2

This application-side module is a basic implementation of the provisioning process handling for Development Kits from Nordic Semiconductor.
It supports five types of out-of-band (OOB) authentication methods and uses the Hardware Information driver to generate a deterministic UUID to uniquely represent the device.
For more information about provisioning in Bluetooth® Mesh, see the :ref:`zephyr:bluetooth_mesh_provisioning` page in Zephyr.

Used primarily in :ref:`bt_mesh_samples` applications, this handler acts as a reference implementation for the application-specific part of provisioning.
It is enabled with the :kconfig:option:`CONFIG_BT_MESH_DK_PROV` Kconfig option and by calling the :c:func:`bt_mesh_dk_prov_init` or :c:func:`bt_mesh_dk_prov_init_with_static_oob` function in main.

The handling of the OOB authentication methods is closely tied to the hardware parameters of the Development Kits from Nordic Semiconductor.
For deployments with custom hardware, do not extend this module.
Instead, create a similar custom module that is tailored specifically to your board capabilities.

Authentication methods
======================

The provisioning handler provides the following OOB authentication methods during provisioning:

Output: Display number
    The Display number OOB method requires access to the application log through a serial connection.
    If selected, the node will print an authentication number in its serial log.
    Enter this number into the provisioner.

    Enabled by :kconfig:option:`CONFIG_BT_MESH_DK_PROV_OOB_LOG`.

Output: Display string
    The Display string OOB method requires access to the application log through a serial connection.
    If selected, the node will print an authentication string in its serial log.
    Enter this number into the provisioner.

    Enabled by :kconfig:option:`CONFIG_BT_MESH_DK_PROV_OOB_LOG`.

Output: Blink
    The Blink OOB method blinks the LEDs a certain number of times.
    Enter the number of blinks into the provisioner.
    The blinks occur at a frequency of two blinks per second, and the sequence is repeated every three seconds.

    Enabled by :kconfig:option:`CONFIG_BT_MESH_DK_PROV_OOB_BLINK`.

Input: Push button
    The Push button OOB method requires the user to press a button the number of times specified by the provisioner.
    After three seconds of inactivity, the button count is sent to the provisioner.

    Enabled by :kconfig:option:`CONFIG_BT_MESH_DK_PROV_OOB_BUTTON`.

    .. note::
        It is also possible for the provisioner to select "No authentication" and skip the OOB authentication.
        This is not recommended, as it compromises the mesh network security.

Static OOB
    The Static OOB method authenticates using a fixed value known to both the device and the provisioner instead of a value exchanged during provisioning.
    To provide the static OOB value, call the :c:func:`bt_mesh_dk_prov_init_with_static_oob` function instead of :c:func:`bt_mesh_dk_prov_init`.

UUID
====

The provisioning handler uses :c:func:`hwinfo_get_device_id` from the ``hwinfo`` driver to generate a unique, deterministic UUID for each device.

The UUID is used in the unprovisioned beacon and the broadcasted Mesh Provisioning Service data.
It allows the Provisioners to uniquely identify the device before starting provisioning.

Node reset button
=================

Enabling the :kconfig:option:`CONFIG_BT_MESH_DK_PROV_RESET_BUTTON` Kconfig option allows you to reset a Mesh node by a long button press on the development kit.
Select the button using the :kconfig:option:`CONFIG_BT_MESH_DK_PROV_RESET_BUTTON_INDEX` Kconfig option.
The time the button must be pressed is set using the :kconfig:option:`CONFIG_BT_MESH_DK_PROV_RESET_BUTTON_HOLD_MS` Kconfig option.
If you release the button before this time has passed, the node is not reset.
The node is reset with the :c:func:`bt_mesh_reset` function, which calls the handler registered with :c:func:`bt_mesh_dk_prov_node_reset_cb_set`, the same as for a Config Node Reset message.
The provisioner is not notified, so the node must be removed from its network database separately.

By default, the button with index 2 is used, which is **Button 3** on nRF53 Series DKs and **Button 2** on nRF54 Series DKs.
The nRF54L15 Tag device has only one button, so it uses index 0.

.. note::
   The application must call the :c:func:`dk_buttons_init` function before the :c:func:`bt_mesh_dk_prov_init` function.
   If the application uses the selected button for another function, that function is also triggered when the button is pressed.

API documentation
=================

| Header file: :ncs-file:`/include/bluetooth/mesh/dk_prov.h`
| Source files: :ncs-file:`/subsys/bluetooth/mesh/dk_prov.c`

.. doxygengroup:: bt_mesh_dk_prov
