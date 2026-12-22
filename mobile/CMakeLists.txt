cmake_minimum_required(VERSION 3.21)
project(MeriseStudioMobile VERSION 2.0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Svg)
find_package(Qt6 COMPONENTS QuickDialogs2 QuickLayouts QUIET)

set(MOBILE_CORE_SOURCES
    src/mobiletypes.h
    src/mobileengine.h
    src/mobileengine.cpp
    src/mobileexporter.h
    src/mobileexporter.cpp
    src/mobilecontroller.h
    src/mobilecontroller.cpp
)

add_library(merise_mobile_core STATIC ${MOBILE_CORE_SOURCES})
target_include_directories(merise_mobile_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(merise_mobile_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Svg
)
if(TARGET Qt6::QuickDialogs2)
    target_link_libraries(merise_mobile_core PUBLIC Qt6::QuickDialogs2)
endif()
if(TARGET Qt6::QuickLayouts)
    target_link_libraries(merise_mobile_core PUBLIC Qt6::QuickLayouts)
endif()

if(MSVC)
    target_compile_options(merise_mobile_core PRIVATE /utf-8 /W3)
else()
    target_compile_options(merise_mobile_core PRIVATE -Wall -Wextra)
endif()

qt_add_executable(MeriseStudioMobile MANUAL_FINALIZATION
    src/main.cpp
    qml.qrc
)

target_link_libraries(MeriseStudioMobile PRIVATE merise_mobile_core)

if(ANDROID)
    set_target_properties(MeriseStudioMobile PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_QML_ROOT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/qml"
        QT_ANDROID_MIN_SDK_VERSION 24
        QT_ANDROID_TARGET_SDK_VERSION 34
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE 201
    )
endif()

qt_finalize_executable(MeriseStudioMobile)

option(BUILD_TESTING "Build mobile automated tests" ON)
if(BUILD_TESTING AND NOT ANDROID)
    enable_testing()
    find_package(Qt6 COMPONENTS Test QUIET)
    if(Qt6Test_FOUND)
        add_executable(test_mobile_core tests/test_mobile_core.cpp qml.qrc)
        target_link_libraries(test_mobile_core PRIVATE merise_mobile_core Qt6::Test)
        add_test(NAME test_mobile_core COMMAND test_mobile_core)
        set_tests_properties(test_mobile_core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
endif()
