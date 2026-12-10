.. _doc_build:

Building the |NCS| documentation
################################

.. contents::
   :local:
   :depth: 2

The |NCS| documentation is written using the reStructuredText markup language (:file:`.rst` file extension) with Sphinx extensions and processed using Sphinx.
API documentation is generated from Doxygen comments.

See :ref:`zephyr:documentation-overview` in the Zephyr developer guide for information about reStructuredText.

Before you start
****************

Before you can build the documentation, you must install the required tools.
The following tool versions have been tested to work:

* Doxygen :ncs-tool-version:`DOXYGEN_VERSION_LINUX`
* Mscgen 0.20
* PlantUML
* Python dependencies as listed in :ref:`python_req_documentation` on the Requirements page

Complete the following steps to install the required tools:

1. If you have not done so already, install the |NCS| as described in :ref:`install_ncs`.
#. Install or update all required :ref:`Python dependencies <requirements_toolchain_python_deps>`.
#. Install the additional Python dependencies for building the documentation by entering the following command in a terminal window in the :file:`ncs` folder.
   `Python virtual environment <Python virtual environments_>`_ needs to be active for the command to work:

   .. code-block:: bash

      pip install -U -r nrf/doc/requirements.txt

#. Install `Doxygen`_.
#. Install `Mscgen`_ and make sure that the ``mscgen`` executable is in your :envvar:`PATH`.
#. Install PlantUML.
   On Windows, you can install `PlantUML from chocolatey`_.

.. _doc_build_steps:

Building documentation output
*****************************

All documentation build files are located in the :file:`ncs/nrf/doc` folder.
The :file:`nrf` subfolder in that directory contains all :file:`.rst` source files that are not directly related to a sample application or a library.
Documentation for samples and libraries is provided in a :file:`README.rst` or another :file:`.rst` file in the same directory as the code.

Building the documentation output requires building the output for all documentation sets that are part of the :ref:`doc_structure`.
Since there are links from the |NCS| documentation set into other documentation sets, the documentation is built in a predefined order.

Complete the following steps to build the documentation output:

1. |open_terminal_window_with_environment|
#. Enter the doc folder :file:`ncs/nrf/doc`.
#. Generate the Ninja build files by entering the following command:

   .. code-block:: console

      cmake -GNinja -S. -B_build

#. Enter the generated build folder:

   .. code-block:: console

      cd _build

#. Run ninja to build the complete documentation by entering the following command:

   .. code-block:: console

      ninja

The documentation output is written to the :file:`doc/_build/html` folder.
Double-click the :file:`index.html` file to display the documentation in your browser.

Alternatively, you can work with just a single documentation set, for example, ``nrf``.
The build system provides individual targets for such a purpose.
If you have not built all documentation sets before, it is recommended to run the following command:

.. parsed-literal::

   ninja *docset-name*-all

Here, *docset-name* is the name of the documentation set, for example, ``nrf``.
This target will build the :ref:`documentation sets <documentation_sets>` that are needed for *docset-name*.
Note that Doxygen-only docsets like ``nrfx`` do not have the ``-all`` target as they have no dependencies.

On subsequent builds, it is recommended to just run the following command:

.. parsed-literal::

   ninja *docset-name*

The last couple of targets mentioned in :ref:`documentation_sets` will only invoke the build for the corresponding documentation set (referred by *docset-name*), assuming that all of its dependencies are available.

Additionally, the ``*docset-name*-live-all`` and ``*docset-name*-live`` targets are provided with equal functionality plus hot reloading.
The advantage of using ``live`` targets is that by just editing and saving changes, a re-build will be triggered and browser window will be refreshed.

.. _caching_and_cleaning:

Caching and cleaning
********************

To speed up the documentation build, Sphinx processes only those files that have been changed since the last build.
This mechanism can sometimes cause issues such as navigation not being updated correctly.

If you experience any of such issues, clean the build folders before you run the documentation build.

To clean all the build files:

.. code-block:: console

   ninja clean

To clean the build folders for a particular documentation set:

.. parsed-literal::

   ninja *docset-name*-clean

Here, *docset-name* is the name of the documentation set, for example, ``nrf``.


.. _optimizing_doc_build_speed:

Optimizing build speed
**********************

The documentation will by default skip generating certain parts like devicetree bindings or hardware feature tables.
These options are enabled in CI when building the documentation before it is published.

You can try them locally by enabling ``-DDTS_BINDINGS=ON`` and ``-DHW_FEATURES=ON``.

.. _building_kconfig_diff:

Building the Kconfig diff
*************************

The Kconfig Reference documentation set can include a :ref:`kconfig:kconfig_diff` page that lists the changes in Kconfig configuration options between the current tree and the previous |NCS| release.
Generating this diff is disabled by default, because it loads the complete Kconfig tree and downloads the Kconfig snapshot of the previous release over the network.
To enable it, set the ``KCONFIGDIFF`` CMake option to ``ON`` when generating the build files:

.. code-block:: console

   cmake -GNinja -S. -B_build -DKCONFIGDIFF=ON

.. _testing_versions:

Testing locally
***************

Documentation sets for different versions of the |NCS| are defined in the :ncs-file:`/doc/versions.json` file.
This file is used to display the :ref:`version drop-down <doc_structure_versions>`.

To test the version drop-down locally, complete the following steps:

1. In the documentation build folder (for example, :file:`_build`), rename the :file:`html` folder to :file:`latest`.
#. Open a command-line window in the documentation build folder and enter the following command to start a Python web server::

      python -m http.server

#. Access http://localhost:8000/latest/index.html with your browser to see the documentation.

To add other versions of the documentation to your local documentation output, build the versions from a tagged release and rename the :file:`html` folder to the respective version (for example, |release_number_tt|).

.. _doc_build_nrfutil_commands:

nRF Util command examples
=========================

The documentation build checks the nRF Util commands in ``nrfutil-command`` directives, described in :ref:`doc_styleguide_nrfutil_commands`.
The build treats a line as a command if it starts with ``nrfutil``, optionally preceded by a ``$`` or ``>`` prompt.
The build reports subcommands and options that do not exist in the nRF Util versions used by the |NCS|, as warnings at the file and line of the command.
The build accepts any value for placeholders in angle brackets, such as ``<serial_number>``.
For directives with the ``:values:`` option, the build checks the commands both with the placeholders and with the example values filled in.

The check is disabled by default.
To enable it, set the ``NRFUTIL_COMMAND_CHECK`` CMake option to ``ON`` when generating the build files:

.. code-block:: console

   cmake -GNinja -S. -B_build -DNRFUTIL_COMMAND_CHECK=ON

The check needs nRF Util on your ``PATH``.
If the build cannot generate the snapshot of the nRF Util commands, for example because nRF Util is not found, it reports a warning.
The buttons that open the nRF Util documentation of the commands are only added when the check is enabled.

Snapshot of the nRF Util commands
---------------------------------

The build checks the commands against a snapshot of the ``--json-args`` output of nRF Util and its commands.
It generates the snapshot in the :file:`nrfutil-specs` folder of the documentation build folder, using the following versions:

* The nRF Util version from the :file:`scripts/tools-versions-<os>.yml` file of the operating system you build on.
* The versions of the nrfutil commands used for validation, with later sources overriding earlier ones in this list:

  #. The ``nrfutil_<command>_ver`` replacements in :file:`doc/nrf/shortcuts.txt` (prose only).
  #. :file:`doc/_extensions/nrfutil_command/pins.yml` for commands not listed under ``nrfutil.subcommands`` in :file:`scripts/tools-versions-<os>.yml`.
  #. The ``nrfutil.subcommands`` entries in :file:`scripts/tools-versions-<os>.yml` (for example ``device``).

  When a subcommand version differs between platform files, the highest version wins.

The build generates the snapshot again only when one of these versions changes.
It installs nRF Util and its commands in a temporary folder, so your nRF Util installation does not change.
Generating the snapshot needs internet access.

To check the documentation against another release of an nRF Util command, change its version in one of these files and build the documentation again.

Commands for specific operating systems
---------------------------------------

The ``--json-args`` output of nRF Util differs between operating systems.
For this reason, the build checks the commands in the Windows, Linux, and macOS tabs only when you build the documentation on that operating system.
To mark a command outside of tabs as specific to an operating system, add the ``:os:`` option to the directive, for example ``:os: windows``.
If a command must not be checked at all, add the ``:no-validate:`` option.

Check in pull requests
----------------------

The documentation build workflow installs nRF Util and sets the ``NRFUTIL_COMMAND_CHECK`` CMake option to ``ON``.
Warnings from the check fail the build, including the warning that the build cannot generate the snapshot.
The workflow caches the snapshot between builds.

.. _doc_build_west_commands:

West command examples
=====================

The documentation build does not check the west commands in ``west-command`` directives, described in :ref:`doc_styleguide_west_commands`.
It links each example to the documentation of its first west command that is listed in the :file:`doc/_extensions/west_command/refs.yml` file.
The build treats a line as a command if it starts with ``west``, optionally preceded by a ``$`` or ``>`` prompt.

The file maps each command to a label, which the build resolves like the ``:ref:`` role.
Labels with the ``zephyr:`` prefix resolve to the Zephyr documentation built with the |NCS| documentation.
An option can map a command to another label.
For example, ``west flash --domain`` links to the section about multi-domain flashing.

If a label does not exist, the build reports an undefined label warning at the example, and the example has no button.
This happens, for example, when a Zephyr update renames a label.
To fix the warning, update the label in the :file:`refs.yml` file.
