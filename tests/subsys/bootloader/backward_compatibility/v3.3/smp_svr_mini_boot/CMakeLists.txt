cmake_minimum_required(VERSION 3.20.0)

set(mini "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../samples/dfu/smp_svr_mini_boot")
set(CONF_FILE "${mini}/prj.conf")
set(EXTRA_CONF_FILE "${mini}/boards/nrf54h20dk_nrf54h20_cpuapp.conf")
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(smp_svr_mini_boot)

target_sources(app PRIVATE ${ZEPHYR_BASE}/samples/subsys/mgmt/mcumgr/smp_svr/src/main.c)
target_sources_ifdef(CONFIG_MCUMGR_TRANSPORT_BT app PRIVATE
  ${ZEPHYR_BASE}/samples/subsys/mgmt/mcumgr/smp_svr/src/bluetooth.c
)
