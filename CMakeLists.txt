# SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.26)

project(swiftconfig LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/out/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/out/lib)

# ---------------------------------------------------------------------------
# Pin upstream pilotclient's build options before add_subdirectory() sees them.
# We only ever link misc/core/gui/input/sound/config - everything else
# (launcher/data/guistandard/plugins/xswiftbus/tests/samples/docs) is unneeded
# and, for xswiftbus/VATSIMAuth, requires access to the private
# swift-project/externals repo that we deliberately avoid depending on.
# EXCLUDE_FROM_ALL below keeps those targets out of `all` even where CMake
# still has to configure them; these options additionally keep configure
# itself from requiring externals we don't have (VATSIMAuth, XPSDK).
# ---------------------------------------------------------------------------
set(SWIFT_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_FS9_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_FSX_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_P3D_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_XPLANE_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_XSWIFTBUS OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_FLIGHTGEAR_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_EMULATED_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_MSFS_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_BUILD_MSFS2024_PLUGIN OFF CACHE BOOL "" FORCE)
set(SWIFT_USE_CRASHPAD OFF CACHE BOOL "" FORCE)
# VATSIMAuth ships only through the private swift-project/externals repo.
# It is used exclusively inside CFSDClient's own protocol implementation
# (fsdclient.cpp, cleanly #ifdef-guarded) - we never construct a CFSDClient,
# so turning this off costs us nothing and removes that dependency entirely.
set(SWIFT_VATSIM_SUPPORT OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/pilotclient EXCLUDE_FROM_ALL)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets LinguistTools)

add_subdirectory(src)

# ---------------------------------------------------------------------------
# Translations. We reuse several upstream gui/ components unmodified (see
# src/CMakeLists.txt / configwizard.ui), so their translatable strings live
# outside src/ entirely - lupdate has to be pointed at those specific files
# too, not just our own tree, or their contexts would never be extracted.
# Upstream's own top-level CMakeLists.txt does not enable LinguistTools at
# all, so this is entirely our own addition.
# ---------------------------------------------------------------------------
set(SWIFTCONFIG_REUSED_UPSTREAM_GUI_FILES
    third_party/pilotclient/src/gui/components/initialdataloadcomponent.cpp
    third_party/pilotclient/src/gui/components/initialdataloadcomponent.ui
    third_party/pilotclient/src/gui/components/installxswiftbuscomponent.cpp
    third_party/pilotclient/src/gui/components/installxswiftbuscomponent.ui
    third_party/pilotclient/src/gui/components/installfsxterrainprobecomponent.cpp
    third_party/pilotclient/src/gui/components/installfsxterrainprobecomponent.ui
    third_party/pilotclient/src/gui/components/settingshotkeycomponent.cpp
    third_party/pilotclient/src/gui/components/settingshotkeycomponent.ui
    third_party/pilotclient/src/gui/components/copymodelsfromotherswiftversionscomponent.cpp
    third_party/pilotclient/src/gui/components/copymodelsfromotherswiftversionscomponent.ui
)

add_custom_target(update_translations
    COMMAND $<TARGET_FILE:Qt6::lupdate>
            ${CMAKE_SOURCE_DIR}/src
            ${SWIFTCONFIG_REUSED_UPSTREAM_GUI_FILES}
            -ts ${CMAKE_SOURCE_DIR}/translations/swiftconfig_zh_CN.ts
            -no-obsolete
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Updating translation source strings (run this after any tr() or .ui string change)"
    VERBATIM
)

add_custom_target(release_translations
    COMMAND $<TARGET_FILE:Qt6::lrelease>
            ${CMAKE_SOURCE_DIR}/translations/swiftconfig_zh_CN.ts
            -qm ${CMAKE_SOURCE_DIR}/translations/swiftconfig_zh_CN.qm
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Compiling translations to .qm"
    VERBATIM
)

# Mirrors CGuiApplication's own deploy_translations target (guiapplication.cpp)
# so a developer build finds the .qm next to the binary without a full install.
add_custom_target(deploy_translations ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_BINARY_DIR}/out/bin/translations
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/translations/swiftconfig_zh_CN.qm
            ${PROJECT_BINARY_DIR}/out/bin/translations/swiftconfig_zh_CN.qm
    COMMENT "Deploying translations to the build tree"
    VERBATIM
)
add_dependencies(deploy_translations release_translations)

install(DIRECTORY ${CMAKE_SOURCE_DIR}/translations/
        DESTINATION bin/translations
        FILES_MATCHING PATTERN "*.qm")
