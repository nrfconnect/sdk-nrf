.. |gl| replace:: guidelines

.. _doc_styleguide:

Documentation |gl|
##################

.. contents::
   :local:
   :depth: 2

The |NCS| documentation is written in the following formats:

* reStructuredText (RST) for conceptual documentation
* Kconfig for configuration documentation
* doxygen for API documentation

RST |gl|
********

See Zephyr's :ref:`zephyr:doc_guidelines` for a short introduction to RST and Zephyr documentation conventions.
More information about RST is available in the `reStructuredText Primer`_.

The |NCS| documentation follows the Zephyr style guide, with the addition of the following rules.

Title and headings
===================

* Keep titles and headings short and to the point.
* Add a reference label above the title.

  For example, this page has the reference label ``.. _doc_styleguide:``.
  You can see this in the `RST source file <RST source file of Documentation guidelines_>`_ of this page.

* Do not repeat the section name in the titles of subpages, such as *sample* when adding a sample.

Table of contents
=================

If your page uses sections, add the ``.. contents::`` directive just under the page title.
This will add a linked table of contents at the top of the page.

For easy navigation, do not include a table of contents if the page has a list of subpages.

Subpages
========

Use the ``.. toctree::`` directive at the bottom of a page to list pages that are located further down in the hierarchy.
For example, the :ref:`documentation` page has a list of subpages, which includes this page you are currently reading.

For a clean structure, pages with the subpages section must not contain heading-based sections or a table of contents.

Linking
=======

You can use different linking and inclusion methods, depending on the content you want to link to.

Hyperlinks
----------

External links
^^^^^^^^^^^^^^

All external links must be defined in the :file:`links.txt` file.
Do not define them directly in the RST file.
This creates one location for validating links, making it easier to update broken links.

Define each link only once in :file:`links.txt`.
If you are adding a new link, make sure it has not already been added.

To use the link, use ```link text`_``.
If you want to change the link text, you can override it with the following syntax: ```new link text <original link text_>`_``.

If you need to use several different link texts for the same link, you can add more default link texts in the :file:`links.txt` file, for example::

   .. _`nRF Programmer`:
   .. _`nRF Programmer mobile app`: https://www.nordicsemi.com/Products/Development-tools/nrf-programmer

Internal links
^^^^^^^^^^^^^^

For internal links, use ``:ref:`` followed by the label of the target document or section in backticks::

   :ref:`target_label`

If the link is targeted to another documentation set, for example Zephyr::

   :ref:`zephyr:coding_style`

If you want to change the link text::

   :ref:`Zephyr coding style <zephyr:coding_style>`

Files in the |NCS| repositories
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

To link to a file in the |NCS| west workspace, use the ``:ncs-file:`` role.
Do not define these links in the :file:`links.txt` file and do not type the GitHub URL manually.
The role builds the URL from the documentation version, and, for files in other repositories, from the revision specified in the :file:`west.yml` file.
This keeps the links valid in each release.

The role also checks that the file exists when the documentation is built.
If the file is missing, the documentation build fails.

Use one of the following forms:

* A path from the root of the ``sdk-nrf`` repository, starting with a slash::

     :ncs-file:`/doc/versions.json`

* A path relative to the file you are editing, for files in the same directory::

     :ncs-file:`prj.conf`

* A path from the root of another repository in the workspace, where the prefix is the project name from the :file:`west.yml` file::

     :ncs-file:`zephyr:/.checkpatch.conf`

The above examples render as follows:

* :ncs-file:`/doc/versions.json`
* :ncs-file:`styleguide.rst`
* :ncs-file:`zephyr:/.checkpatch.conf`

By default, the link text is the name of the file, without the path.
To use a different link text, place the path in angle brackets::

   :ncs-file:`configuration file <prj.conf>`

For example, :ncs-file:`documentation style guide <styleguide.rst>` links to the source file of this page.

.. note::
   The ``:ncs-file:`` role is only available in the |NCS| documentation set.
   Do not use it in files that are also included in other documentation sets.

If you want to show a file path without linking to it, use the ``:file:`` role instead.

.. note::
   The |NCS| documentation set also provides the ``:zephyr_file:`` and ``:module_file:`` roles, which come from the Zephyr documentation extensions.
   Do not use them in new content.
   In the |NCS| documentation set, these roles do not verify that the file exists, so the links break silently when a file is moved or renamed.
   Use ``:ncs-file:`` instead.

Replacements
------------

If you need to repeat some information, do not duplicate the text.
Use the ``.. |tag| replace:: replacement`` command to reuse the text.
Whenever you use the tag in an RST document, it will be replaced with the text specified for the tag.

You can reuse the content with the tag either on one page or on multiple pages:

* To reuse the text on one page, define the ``|tag|`` and the replacement text before the reference label and the page title.
* To reuse the text on multiple pages, define the ``|tag|`` and the replacement text in :ncs-file:`/doc/nrf/shortcuts.txt`.

For example, on this page, the ``|gl|`` tag is defined for local usage and will be replaced with |gl|.
This tag is not available on other pages.
The page is also using the ``|NCS|`` tag that is defined in :file:`shortcuts.txt` and can be used on all documentation pages in the |NCS| project.

Links inside replacements
^^^^^^^^^^^^^^^^^^^^^^^^^

If the text of a ``.. |tag| replace::`` substitution contains a hyperlink, use an anonymous reference instead of a named reference.
An anonymous reference ends with a double trailing underscore, as shown in the following example::

   .. |example_tag| replace:: Contact `Technical Support team <DevZone_>`__ if you need assistance.

.. note::
   Do not use a single trailing underscore (```link text <target_>`_``) for links inside a ``replace::`` substitution.
   Newer versions of docutils parse references differently within substitutions, and the single-underscore form causes a documentation build failure.
   This does not apply to normal, non-substituted links elsewhere in an RST file, where the single-underscore form is still correct.

Doxybridge
----------

The Doxybridge Sphinx plugin provides a bridge between RST and doxygen.

The doxygen documentation is not automatically included in RST.
Therefore, every group must be explicitly added to an RST file.
For example, the code below adds the ``bluetooth_throughput`` group to the RST document, and includes the public members of any classes in the group.

.. code-block:: none

   .. doxygengroup:: bluetooth_throughput

.. note::
   Including a group on a page does not include all its subgroups automatically.
   To include subgroups, add the ``:inner:`` option.

   However, if subgroups are defined in separate files, you should rather list them manually on the page of the group they belong to, so that you can include information on where they are defined.

To link directly to a doxygen reference from RST, use the following C domain roles:

* Function: ``:c:func:``
* Structure: ``:c:struct:``
* Type: ``:c:type:``
* Enum (the list): ``:c:enum:``
* Enumerator (an item): ``:c:enumerator:``
* Macro or define: ``:c:macro:``
* Structure member: ``:c:member:``

Kconfig
-------

To link to the Kconfig options from RST, use the ``:kconfig:option:`` domain::

   :kconfig:option:`CONFIG_DEBUG`

.. _doc_styleguide_nrfutil_commands:

nRF Util commands
=================

Use the ``nrfutil-command`` directive for examples of nRF Util commands.
The directive renders the example like a ``code-block`` directive with the ``console`` language, and it also does the following:

* Checks each line that starts with ``nrfutil`` against the nRF Util version used by the |NCS|.
  The documentation build fails if a subcommand or option does not exist.
* Replaces substitutions, such as ``|release|``, with their values.
* Shows placeholders in angle brackets, such as ``<serial_number>``, in italics.
* Adds links to the nRF Util documentation of the commands after the example.

See the following example:

.. code-block:: none

   .. nrfutil-command::

      nrfutil device program --firmware <hex_file> --serial-number <serial_number>

Write placeholders in angle brackets, not as emphasis, because the directive does not process inline markup other than substitutions.
To use a language other than ``console``, add it as the argument, such as ``.. nrfutil-command:: shell``.
The directive accepts the options of the ``code-block`` directive, such as ``:caption:``.

The check does not cover commands in Windows and macOS tabs, because it uses the Linux version of nRF Util.
If a command must not be checked, add the ``:no-validate:`` option to the directive.
For more information about the check, see :ref:`doc_build_nrfutil_commands`.

.. _doc_styleguide_west_commands:

West commands
=============

Use the ``west-command`` directive for examples of west commands.
The directive renders the example like the ``nrfutil-command`` directive.
It supports the same placeholders, substitutions, and options, except for ``:no-validate:`` and ``:os:``.
Instead of checking the commands, it adds a button that opens the documentation of the first west command in the example.

See the following example:

.. code-block:: none

   .. west-command::

      west build -b <board_target> -p

The button opens the Zephyr documentation of a Zephyr command, such as ``west build``.
For an |NCS| command, such as ``west ncs-sbom``, it opens the |NCS| documentation.
The :file:`doc/_extensions/west_command/refs.yml` file lists the documentation page of each command.
If a command is missing from the file, the example has no button.
For more information about the links, see :ref:`doc_build_west_commands`.

The example can also include commands that prepare the west commands, such as ``cd``.
Do not link to the documentation of the west command in the text around the example, because the button links to it.

Kconfig |gl|
************

The |NCS| documentation follows Zephyr's :ref:`zephyr:kconfig_style` and :ref:`zephyr:kconfig_tips_and_tricks`, with the addition of the following rules.

See Zephyr's :ref:`zephyr:kconfig` for a short introduction to Kconfig.

Additions to file structure
===========================

In addition to the Zephyr guidelines for :ref:`File Organization <zephyr:kconfig_style>`, observe the following guidelines in the |NCS|:

* Always include the Nordic Semiconductor copyright header at the top of the Kconfig file in the |NCS|.

  .. code-block:: kconfig

     #
     # Copyright (c) YEAR Nordic Semiconductor
     #
     # SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
     #

* For subsystems and libraries, include the standard logging template:

   .. code-block:: kconfig

      module = MODULE_NAME
      module-str = Module description
      source "$(ZEPHYR_BASE)/subsys/logging/Kconfig.template.log_config"

  Place this at the end of the module's configuration section, before the final ``endif``.

Additions to symbol naming and structure
========================================

In addition to the Zephyr guidelines for :ref:`Symbol Naming and Structure <zephyr:kconfig_style>`, observe the following guidelines in the |NCS|:

* General:

  * Use title case for the first word only (except proper nouns).
  * Write clear, complete sentences ending with a period.

* Prompts:

  * Keep prompts concise.
    If needed, you can add more detailed information in the help text.
  * Avoid redundant phrases like "Enable support for" - use the feature name only.
    Prompts starting with "Enable" are invalid and can trigger CI failures.
    However, you can use "Enable" in the help text to explain what the feature does.
  * Always include units in the prompt (for example, "in milliseconds" or "in bytes").
    Also consider including units in the option's symbol name (for example, ``MY_BUFFER_SIZE_BYTES``).
  * Depending on the option status:

    * If it is experimental, add the `` [EXPERIMENTAL]`` tag to the end of the prompt (with a space before it).
    * If it is deprecated, add the `` [DEPRECATED]`` tag to the end of the prompt (with a space before it).
    * If it is informational only or an option set by :ref:`sysbuild <configuration_system_overview_sysbuild>`, add the `` (informative only, do not change)`` information to the end of the prompt (with a space before it).

* ``help`` text:

  * Required for all complex configuration options.
    If the option is very simple (without dependencies or defaults), you can omit the help text.
  * Explain what the option does, not just repeat the prompt.
  * When the prompt includes units (for example, "in milliseconds" or "in bytes") and the option involves conversions or calculations, include the units in the help text too.
  * For thresholds or limits, explain the implications of different values.

Symbol-specific patterns
------------------------

Follow these patterns based on the Kconfig option symbol type:

``bool`` symbols
^^^^^^^^^^^^^^^^

Start help text with an imperative verb.

.. code-block:: kconfig

   config MY_FEATURE
     bool "My feature"
     depends on MY_DEPENDENCY
     help
       Enable support for my feature. This feature provides...

..

.. note::
   Use verbs such as *Enable*, *Allow*, *Use*, *Set*, or *Control*.
   Avoid starting with "This option..." or using third-person forms ("Enables").

Example:

.. literalinclude:: ../../../../subsys/dm/Kconfig
   :language: kconfig
   :start-after: if DM_MODULE
   :end-before: config DM_TIMESLOT_RESCHEDULE

``int`` symbols
^^^^^^^^^^^^^^^

Start the prompt and help text with a noun phrase describing the value.

.. code-block:: kconfig

   config MY_BUFFER_SIZE
      int "Buffer size in bytes"
      default 256
      help
        Size of the buffer used for data processing.

..

.. note::
   Use noun phrases only.
   Avoid starting with verbs like "Set this" or "Configure."

Example:

.. literalinclude:: ../../../../subsys/dm/Kconfig
   :language: kconfig
   :start-after: has succeeded.
   :end-before: config DM_MIN_TIME_BETWEEN_TIMESLOTS_US

``hex`` symbols
^^^^^^^^^^^^^^^

Start the prompt and help text with a noun phrase describing the value.

.. code-block:: kconfig

   config FW_INFO_OFFSET
      hex "Firmware info location offset"
      default 0x200
      help
        Offset location of firmware information inside the current firmware image.
        Valid values are 0x0, 0x200, 0x400, 0x600, 0x800.

.. note::
   Always provide help text explaining the meaning of values and valid ranges.

Example:

.. literalinclude:: ../../../../subsys/fw_info/Kconfig
   :language: kconfig
   :start-after: Only provide APIs to locate metadata.
   :end-before: config FW_INFO_FIRMWARE_VERSION

``string`` symbols
^^^^^^^^^^^^^^^^^^

Start the prompt and help text with a noun phrase describing what the string represents.

.. code-block:: kconfig

   config MY_VERSION_STRING
      string "Application version identifier"
      default "1.0.0"
      help
        Version string in semantic versioning format (MAJOR.MINOR.PATCH).
        Used for tracking releases and compatibility.

Example:

.. literalinclude:: ../../../../lib/lte_link_control/Kconfig
   :language: kconfig
   :start-after: if LTE_LOCK_PLMN
   :end-before: endif # LTE_LOCK_PLMN

Comments
--------

* Use comments sparingly and only when needed to explain complex dependencies or unusual configurations.
* Add comments to ``endif`` statements for readability:

  .. code-block:: kconfig

     endif # MY_FEATURE

Additions to naming conventions
===============================

In addition to the Zephyr guidelines for :ref:`Naming Conventions <zephyr:kconfig_style>`, observe the following guidelines in the |NCS|:

* Use consistent prefixes for related options (for example, ``SAMPLE_NAME_*`` or ``LIB_NAME_*``).
* Use descriptive option names that indicate the option's purpose.
* Use the prefix ``NCS_`` (for example, ``NCS_SAMPLE_NAME_*``) for options that are specific to a repo forked by the |NCS| ("noups").
* If the option is about setting a value, consider including units in the option's symbol name (for example, ``MY_BUFFER_SIZE_BYTES``).

Additions to configuration symbol organization
==============================================

In addition to the Zephyr guidelines for :ref:`Configuration Symbol Organization <zephyr:kconfig_style>`, observe the following guidelines in the |NCS|:

* For Kconfig files that include new Kconfig options, use the following pattern:

  .. code-block:: kconfig

     [... menu type ...]

     config SAMPLE_OPTION_1
         int "Option 1"
         default 100
         help
           Description of option 1.

     config SAMPLE_OPTION_2
         bool "Option 2"
         help
           Enable option 2 functionality.

     [... more config options ...]

     endmenu

     source "Kconfig.zephyr"

* The opening ``menu type`` statement can have the following values:

  * ``menu`` for a new container menu to be added to the hierarchy.
    This menu type cannot be toggled.
    Use it for samples or for subsystems that are always included.

    Example of how it is rendered:

    .. code-block:: kconfig

       [*] Download sample --->
           [*] Use TLS/DTLS
               (42) Security tag

  * ``menuconfig`` for the enabling feature, in accordance with the Zephyr guidelines.
    This menu type can have suboptions and can be toggled.
    Use it for libraries or subsystems that can be enabled or disabled.

    Example of how it is rendered:

    .. code-block:: kconfig

       [*] Enhanced ShockBurst
           (32) Maximum payload size
           (8)  TX buffer length

  * ``mainmenu`` for the name of the top-level menu.
    This menu type cannot have suboptions and cannot be toggled.
    Use it for applications or when you want to replace the default menu naming.

    Example of how it is rendered:

    .. code-block:: kconfig

       ====== Matter Lock sample application ======
           (10) Maximum number of users
           (4)  Maximum credentials per user

* Symbol types (such as ``bool``, ``int``, ``hex``, ``string``) come before ``depends on``.
* Add the source statement for ``Kconfig.zephyr`` at the end without wrapping it in a menu.

Example:

.. literalinclude:: ../../../../samples/debug/ppi_trace/Kconfig
   :language: kconfig

Doxygen |gl|
************

These are the |gl| for the doxygen-based API documentation.

General documentation |gl|
==========================

* Always write full sentences, and end them with a period.

  * *Exception:* Sentence fragments are acceptable for descriptions of variables, structs, and enums.
* Ensure that all documented items belong to a correct group (see the section below).
* Use capitalization sparingly.
  When in doubt, use lowercase.
* Break the line after 100 characters.
* Use ``@note`` only in the details section, and only when really needed for emphasis.
* Use ``@warning`` only if an operating procedure or practice, which, if not correctly followed, could result in personal injury or loss of life.

File headers and groups
=======================

* ``@file`` element is always required at the start of a file.
* ``@brief`` is not needed for ``@file``.
* ``@defgroup`` or ``@addgroup`` usually follows ``@file``.
  You can divide a file into several groups.

  * ``@{`` must open the group, ``@}`` must close it.
* Add ``@brief`` for every defgroup.

  * ``@details`` is optional within the defgroup.

.. code-block:: c

   /**
    * @file
    * @defgroup bt_gatt_pool BLE GATT attribute pool API
    * @{
    * @brief BLE GATT attribute pools.
    */

   #ifdef __cplusplus
   extern "C" {
   #endif

   #include <zephyr/bluetooth/gatt.h>
   #include <zephyr/bluetooth/uuid.h>

   /**
    *  @brief Register a primary service descriptor.
    *
    *  @param _svc GATT service descriptor.
    *  @param _svc_uuid_init Service UUID.
    */
   #define BT_GATT_POOL_SVC_GET(_svc, _svc_uuid_init)   \
   {                                                    \
      struct bt_uuid *_svc_uuid = _svc_uuid_init;       \
      bt_gatt_pool_svc_get(_svc, _svc_uuid);            \
   }

   [...]
   /** @brief Return a CCC descriptor to the pool.
    *
    *  @param attr Attribute describing the CCC descriptor to be returned.
    */
   void bt_gatt_pool_ccc_put(struct bt_gatt_attr const *attr);

   #if CONFIG_BT_GATT_POOL_STATS != 0
   /** @brief Print basic module statistics (containing pool size usage).
   */
   void bt_gatt_pool_stats_print(void);
   #endif

   #ifdef __cplusplus
   }
   #endif

   /**
    * @}
    */


Functions
=========

* Do not use ``@fn``. Instead, document each function where it is defined.
* ``@brief`` is mandatory.

  * Start the brief with the imperative form (for example "do something").

    .. code-block:: none

       /** @brief Request a read operation to be executed from Secure Firmware.

       /** @brief Send Boot Keyboard Input Report.

* ``@details`` is optional.
  You can introduce the additional information using ``@details`` or a blank line after ``@brief``.
* Use ``@param`` for every parameter.

  * Always add a parameter description.
    Use a sentence fragment (no verb) with a period at the end.
  * Make sure the parameter documentation within the function is consistently using the parameter type: ``[in]``, ``[out]``, or ``[in,out]``.

    .. code-block:: none

       * @param[out] destination Pointer to destination array where the content is
       *                         to be copied.
       * @param[in]  addr        Address to be copied from.
       * @param[in]  len         Number of bytes to copy.

* If you include more than one ``@sa`` ("see also" - optional), add them like this::

      @sa first_function
      @sa second_function

* Use ``@return`` or ``@retval`` instead of ``@returns``.

  * Use ``@return`` to describe a generic return value without a specific value (for example, ``@return The length of ...``, ``@return The handle``).
    Usually, there is only one return value.

    .. code-block:: none

       *  @return  Initializer that sets up the pipe, length, and byte array for
       *           content of the TX data.

  * Use ``@retval`` for specific return values (for example, ``@retval true``, ``@retval CONN_ERROR``).
    Describe the condition for each of the return values (for example, "If the function completes successfully" or "If the connection cannot be established").

    .. code-block:: none

       *  @retval 0 If the operation was successful.
       *            Otherwise, a (negative) error code is returned.
       *  @retval (-ENOTSUP) Special error code used when the UUID
       *            of the service does not match the expected UUID.

Here is an example of a fully defined function:

.. code-block:: c

   /** @brief Request a random number from the Secure Firmware.
    *
    * This function provides a True Random Number from the on-board random number generator.
    *
    * @note Currently, the RNG hardware runs each time this function is called. This
    *       consumes significant time and power.
    *
    * @param[out] output  The random number. Must be at least @p len long.
    * @param[in]  len     The length of the output array. Currently, @p len must be
    *                     144.
    * @param[out] olen    The length of the random number provided.
    *
    * @retval 0        If the operation was successful.
    * @retval -EINVAL  If @p len is invalid. Currently, @p len must be 144.
    */
    int spm_request_random_number(uint8_t *output, size_t len, size_t *olen);

Enums
=====

Place the documentation block above the enum.
The documentation for the elements inside the enum can be above them or inline.

An example with documentation preceding the documented element:

.. code-block:: c

   /** HID Service Protocol Mode events. */
   enum hids_pm_evt {

      /** Boot mode entered. */
      HIDS_PM_EVT_BOOT_MODE_ENTERED,

      /** Report mode entered. */
      HIDS_PM_EVT_REPORT_MODE_ENTERED,
    };

An example with the documentation inline (note the less than sign `<` after the asterisks `**`):

.. code-block:: c

   /** @brief PDN library event. */
   enum pdn_event {
           PDN_EVENT_CNEC_ESM,		/**< +CNEC ESM error code. */
           PDN_EVENT_ACTIVATED,		/**< PDN connection activated. */
           PDN_EVENT_DEACTIVATED,	/**< PDN connection deactivated. */
           PDN_EVENT_IPV6_UP,		/**< PDN has IPv6 connectivity. */
           PDN_EVENT_IPV6_DOWN,		/**< PDN has lost IPv6 connectivity. */

Structs
=======

The documentation block must precede the documented element.

In the header file:

.. code-block:: c

   /** @brief Event header structure.
    *
    * @warning When an event structure is defined, application event header must be placed
    *          as the first field.
    */
   struct app_event_header {

           /** Linked list node used to chain events. */
      sys_dlist_t node;

           /** Pointer to the event type object. */
      const struct event_type *type_id;
   };


.. note::
   Always add a name for the struct.
   Avoid using unnamed structs due to `Sphinx parser issue`_.

References
==========

To link to functions, enums, or structs from within doxygen itself, use the ``@ref`` keyword.

.. code-block:: none

   /** @brief Event header structure.
    *  Use this structure with the function @ref function_name and
    *  this structure is related to another structure, @ref structure_name.
    */

Typedefs
========

The documentation block must precede the documented element.

.. code-block:: c

   /**
    * @brief Download client asynchronous event handler.
    *
    * Through this callback, the application receives events, such as
    * download of a fragment, download completion, or errors.
    *
    * If the callback returns a non-zero value, the download stops.
    * To resume the download, use @ref download_client_start().
    *
    * @param[in] event   The event.
    *
    * @retval 0 The download continues.
    * @retval non-zero The download stops.
    */
    typedef int (*download_client_callback_t)(const struct download_client_evt *event);

Inclusion in RST files
======================

To include the doxygen documentation in the RST files, use the ``.. doxygengroup::`` directive and the doxygen group name.

.. code-block:: console

   API documentation
   *****************

   | Header file: :file:`include/bluetooth/gatt_dm.h`
   | Source file: :file:`subsys/bluetooth/gatt_dm.c`

   .. doxygengroup:: bt_gatt_dm
