cmake_minimum_required(VERSION 3.16)
project(MeriseStudio VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Svg)

set(CORE_SOURCES
    src/core/geometry.h
    src/core/layout.h
    src/core/sql_parser.h
    src/core/fd.h
    src/core/learning.h
    src/core/i18n.h
    src/core/icons.h
    src/core/settings.h
    src/core/settings.cpp
    src/core/merise.h
    src/canvas/shapes.h
    src/canvas/diagram.h
    src/canvas/diagram.cpp
)

set(UI_SOURCES
    src/ui/palettewidget.h
    src/ui/inspectorwidgets.h
    src/ui/sqleditorwidget.h
    src/ui/fddialog.h
    src/ui/exercisepackage.h
    src/ui/learndialog.h
    src/ui/teacherdialog.h
    src/ui/settingsdialog.h
    src/ui/settingsdialog.cpp
    src/ui/aboutdialog.h
    src/app/mainwindow.h
    src/app/mainwindow.cpp
)

add_library(merise_core STATIC ${CORE_SOURCES})
target_include_directories(merise_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(merise_core PUBLIC Qt6::Widgets Qt6::Svg)

set(PLATFORM_SOURCES)
if(WIN32)
    list(APPEND PLATFORM_SOURCES packaging/merise-studio.rc)
endif()
if(APPLE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/packaging/merise-studio.icns")
    set(MACOS_ICON "${CMAKE_CURRENT_SOURCE_DIR}/packaging/merise-studio.icns")
    set_source_files_properties(${MACOS_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
    list(APPEND PLATFORM_SOURCES ${MACOS_ICON})
endif()

add_executable(MeriseStudio WIN32 MACOSX_BUNDLE
    main.cpp
    ${UI_SOURCES}
    ${PLATFORM_SOURCES}
    resources.qrc
)
target_link_libraries(MeriseStudio PRIVATE merise_core)

if(APPLE)
    set_target_properties(MeriseStudio PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "Merise Studio"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.digitalmind.merisestudio"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_INFO_STRING "Merise Studio — Metoushela Walker & Digital Mind"
        MACOSX_BUNDLE_ICON_FILE "merise-studio.icns"
    )
endif()

if(MSVC)
    target_compile_options(merise_core PRIVATE /utf-8 /W3)
    target_compile_options(MeriseStudio PRIVATE /utf-8 /W3)
else()
    target_compile_options(merise_core PRIVATE -Wall -Wextra)
    target_compile_options(MeriseStudio PRIVATE -Wall -Wextra)
endif()

option(BUILD_TESTING "Build automated unit tests" ON)
if(BUILD_TESTING)
    enable_testing()

    add_executable(test_geometry tests/test_geometry.cpp)
    add_test(NAME test_geometry COMMAND test_geometry)

    add_executable(test_layout tests/test_layout.cpp)
    add_test(NAME test_layout COMMAND test_layout)

    add_executable(test_sql_parser tests/test_sql_parser.cpp)
    add_test(NAME test_sql_parser COMMAND test_sql_parser)

    add_executable(test_fd tests/test_fd.cpp)
    add_test(NAME test_fd COMMAND test_fd)

    add_executable(test_learning tests/test_learning.cpp)
    add_test(NAME test_learning COMMAND test_learning)

    find_package(Qt6 COMPONENTS Test QUIET)
    if(Qt6Test_FOUND)
        add_executable(test_qt_canvas tests/test_qt_canvas.cpp src/ui/sqleditorwidget.h)
        target_link_libraries(test_qt_canvas PRIVATE merise_core Qt6::Test)
        add_test(NAME test_qt_canvas COMMAND test_qt_canvas)
        set_tests_properties(test_qt_canvas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()
