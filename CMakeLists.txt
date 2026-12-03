
cmake_minimum_required(VERSION 3.25)

project(AETHER VERSION 3.0.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.12 REQUIRED COMPONENTS Widgets Concurrent Network)

set(AETHER_SOURCES
    src/i18n/AetherI18n.h
    src/i18n/AetherI18n.cpp
    src/ui/widgets/AetherTheme.h
    src/ui/widgets/AetherMetricCard.h
    src/ui/widgets/AetherInfoButton.h
    src/ui/widgets/AetherDashboardHelpDialog.h
    src/ui/widgets/AetherDashboardHelpDialog.cpp
    src/ui/widgets/AetherProgressBar.h
    src/ui/widgets/InstalledMemory.h
    src/ui/widgets/InstalledMemory.cpp
    src/ui/widgets/AetherGauge.h
    src/ui/widgets/AetherGauge.cpp
    src/ui/widgets/AetherChartWidget.h
    src/ui/widgets/AetherChartWidget.cpp
    src/ui/widgets/AetherSidebar.h
    src/ui/widgets/AetherSidebar.cpp
    src/ui/widgets/PageWidgets.h
    src/ui/windows/MainWindow.h
    src/ui/windows/MainWindow.cpp
    src/pages/dashboard/DashboardPage.h
    src/pages/dashboard/DashboardPage.cpp
    src/pages/cpu/CpuPage.h
    src/pages/cpu/CpuPage.cpp
    src/pages/gpu/GpuPage.h
    src/pages/gpu/GpuPage.cpp
    src/pages/ram/RamPage.h
    src/pages/ram/RamPage.cpp
    src/pages/storage/StoragePage.h
    src/pages/storage/StoragePage.cpp
    src/pages/network/NetworkPage.h
    src/pages/network/NetworkPage.cpp
    src/pages/settings/SettingsPage.h
    src/pages/settings/SettingsPage.cpp
)

add_executable(AETHER WIN32 src/main.cpp resources/aether.qrc resources/aether.rc ${AETHER_SOURCES})
target_link_libraries(AETHER PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Network PowrProf Psapi Iphlpapi Ws2_32)

add_executable(AETHER_smoke src/tests/page_smoke.cpp ${AETHER_SOURCES})
target_link_libraries(AETHER_smoke PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Network PowrProf Psapi Iphlpapi Ws2_32)

find_program(AETHER_LRELEASE NAMES lrelease lrelease-qt6
    HINTS "${Qt6_DIR}/../../../bin" "${CMAKE_PREFIX_PATH}/bin")
if(NOT AETHER_LRELEASE)
    message(FATAL_ERROR "Qt lrelease is required for AETHER translations")
endif()
set(AETHER_QM_FILES)
foreach(language IN ITEMS it en fr de es)
    set(ts_file "${CMAKE_CURRENT_SOURCE_DIR}/translations/aether_${language}.ts")
    set(qm_file "${CMAKE_CURRENT_BINARY_DIR}/i18n/aether_${language}.qm")
    add_custom_command(OUTPUT "${qm_file}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/i18n"
        COMMAND "${AETHER_LRELEASE}" "${ts_file}" -qm "${qm_file}"
        DEPENDS "${ts_file}"
        VERBATIM)
    list(APPEND AETHER_QM_FILES "${qm_file}")
endforeach()
add_custom_target(AETHER_translations ALL DEPENDS ${AETHER_QM_FILES})
add_dependencies(AETHER AETHER_translations)
add_dependencies(AETHER_smoke AETHER_translations)

enable_testing()
add_test(NAME AETHER_smoke COMMAND $<TARGET_FILE:AETHER_smoke>)
set_tests_properties(AETHER_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=windows")
