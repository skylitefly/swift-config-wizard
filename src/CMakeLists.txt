# SPDX-FileCopyrightText: Copyright (C) swift-config-wizard Contributors
# SPDX-License-Identifier: GPL-3.0-or-later

add_executable(swiftconfig WIN32
        main.cpp
        installpickerdialog.h
        installpickerdialog.cpp
        configwizard.h
        configwizard.cpp
        configwizard.ui
        pages/serverspage.h
        pages/serverspage.cpp
        pages/configsimulatorcomponent.h
        pages/configsimulatorcomponent.cpp
        pages/configsimulatorcomponent.ui
        pages/configsimulatorsetupcomponent.h
        pages/configsimulatorsetupcomponent.cpp
        pages/copysettingsandcachescomponent.h
        pages/copysettingsandcachescomponent.cpp
        pages/copysettingsandcachescomponent.ui
        pages/firstmodelsetcomponent.h
        pages/firstmodelsetcomponent.cpp
        pages/firstmodelsetcomponent.ui
)

target_include_directories(swiftconfig PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(swiftconfig
        PRIVATE
        Qt::Core
        Qt::Widgets
        misc
        core
        gui
)

if(APPLE)
    target_link_libraries(swiftconfig PRIVATE input)
    set_target_properties(swiftconfig PROPERTIES MACOSX_BUNDLE TRUE)
endif()

add_dependencies(swiftconfig resources)

if(APPLE)
    install(TARGETS swiftconfig BUNDLE DESTINATION bin)
else()
    install(TARGETS swiftconfig)
endif()
