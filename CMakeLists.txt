cmake_minimum_required(VERSION 3.20)
project(LSLLiveSignalViewer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

option(STATIC_BUILD "Build a fully static executable" OFF)

# Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

# liblsl via FetchContent
include(FetchContent)

if(STATIC_BUILD)
    set(LSL_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
    liblsl
    GIT_REPOSITORY https://github.com/sccn/liblsl.git
    GIT_TAG        v1.16.2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(liblsl)

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/StreamDiscovery.cpp
    src/LslInletThread.cpp
    src/LiveChartView.cpp
    src/StreamSidebar.cpp
)

set(HEADERS
    src/MainWindow.h
    src/StreamDiscovery.h
    src/LslInletThread.h
    src/LiveChartView.h
    src/StreamSidebar.h
)

if(WIN32 AND STATIC_BUILD)
    add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS} app.rc)
elseif(WIN32)
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} app.rc)
else()
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Charts
    lsl
)

if(STATIC_BUILD AND WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        ws2_32 winmm iphlpapi dwmapi uxtheme
    )
    target_compile_definitions(${PROJECT_NAME} PRIVATE QT_STATICPLUGIN)
    find_package(Qt6 COMPONENTS QWindowsIntegrationPlugin QUIET)
    if(TARGET Qt6::QWindowsIntegrationPlugin)
        target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::QWindowsIntegrationPlugin)
    endif()
elseif(NOT STATIC_BUILD)
    if(WIN32)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:lsl>
                $<TARGET_FILE_DIR:${PROJECT_NAME}>
        )
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms
        )
    endif()
endif()

if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.augcoglab.lsllivesignalviewer"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        INSTALL_RPATH "@executable_path/../Frameworks"
    )
endif()

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin BUNDLE DESTINATION .)
