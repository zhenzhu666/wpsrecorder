cmake_minimum_required(VERSION 3.24)
project(wpsrecorder VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "Use Windows x64 with MSVC")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use the x64 generator platform")
endif()
set(FFMPEG_ROOT "" CACHE PATH "Project-local FFmpeg shared development package")
set(VCPKG_INSTALLED_ROOT "" CACHE PATH "Read-only existing x64-windows prefix")
if(NOT IS_DIRECTORY "${FFMPEG_ROOT}/include/libavcodec")
    message(FATAL_ERROR "Set FFMPEG_ROOT to the extracted development package")
endif()
list(PREPEND CMAKE_PREFIX_PATH "${VCPKG_INSTALLED_ROOT}/share/cmake" "${VCPKG_INSTALLED_ROOT}")
find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets Network Multimedia MultimediaWidgets)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(GTest CONFIG REQUIRED)
file(REAL_PATH "${VCPKG_INSTALLED_ROOT}" _qt_prefix)
foreach(target Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Network Qt5::Multimedia Qt5::MultimediaWidgets GTest::gtest GTest::gtest_main)
    get_target_property(location ${target} IMPORTED_LOCATION_RELEASE)
    cmake_path(IS_PREFIX _qt_prefix "${location}" NORMALIZE selected_prefix)
    if(NOT selected_prefix)
        message(FATAL_ERROR "${target} resolved outside VCPKG_INSTALLED_ROOT: ${location}")
    endif()
endforeach()

add_library(phase1_dependencies INTERFACE)
target_compile_options(phase1_dependencies INTERFACE /utf-8)
target_include_directories(phase1_dependencies INTERFACE "${FFMPEG_ROOT}/include")
target_link_libraries(phase1_dependencies INTERFACE Qt5::Core Qt5::Gui Qt5::Widgets
    Qt5::Network Qt5::Multimedia Qt5::MultimediaWidgets)
foreach(component avcodec avformat avutil avfilter swscale swresample)
    find_library(FFMPEG_${component}_LIB NAMES ${component} PATHS "${FFMPEG_ROOT}/lib" NO_DEFAULT_PATH REQUIRED)
    cmake_path(IS_PREFIX FFMPEG_ROOT "${FFMPEG_${component}_LIB}" NORMALIZE selected_ffmpeg)
    if(NOT selected_ffmpeg)
        message(FATAL_ERROR "Cached ${component} library is outside FFMPEG_ROOT; configure a clean build directory")
    endif()
    target_link_libraries(phase1_dependencies INTERFACE "${FFMPEG_${component}_LIB}")
endforeach()

get_filename_component(MSVC_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
find_program(DUMPBIN_EXECUTABLE dumpbin PATHS "${MSVC_BIN}" NO_DEFAULT_PATH REQUIRED)
function(phase1_runtime target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/../tools/phase1/prepare_runtime.py"
            --binary "$<TARGET_FILE:${target}>" --dumpbin "${DUMPBIN_EXECUTABLE}"
            --qt-prefix "${VCPKG_INSTALLED_ROOT}" --ffmpeg-root "${FFMPEG_ROOT}"
        VERBATIM)
endfunction()

add_executable(dependency_probe probes/dependencies.cpp)
target_link_libraries(dependency_probe PRIVATE phase1_dependencies)
phase1_runtime(dependency_probe)

add_library(wpsrecorder_foundation STATIC recording/options.cpp recording/session.cpp support/output_file.cpp support/settings.cpp)
target_link_libraries(wpsrecorder_foundation PUBLIC Qt5::Core)
target_include_directories(wpsrecorder_foundation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(wpsrecorder_foundation PUBLIC /utf-8)

add_library(wpsrecorder_recording STATIC recording/encoder.cpp recording/muxer.cpp recording/format_profile.cpp recording/audio_capture.cpp recording/audio_mixer.cpp recording/compositor.cpp recording/screenshot.cpp)
target_link_libraries(wpsrecorder_recording PUBLIC wpsrecorder_foundation phase1_dependencies)

cmake_host_system_information(RESULT windows_sdk QUERY WINDOWS_REGISTRY
    "HKLM/SOFTWARE/Microsoft/Windows Kits/Installed Roots" VALUE KitsRoot10 VIEW 32)
file(TO_CMAKE_PATH "${windows_sdk}" windows_sdk)
find_path(CPPWINRT_INCLUDE NAMES winrt/Windows.Graphics.Capture.h
    PATHS "${windows_sdk}/Include/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/cppwinrt" NO_DEFAULT_PATH REQUIRED)
target_sources(wpsrecorder_recording PRIVATE recording/video_capture.cpp
    media/media_reader.cpp media/editor.cpp media/export_job.cpp media/player.cpp gui/gui_text.cpp)
target_include_directories(wpsrecorder_recording PRIVATE "${CPPWINRT_INCLUDE}")
target_compile_definitions(wpsrecorder_recording PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(wpsrecorder_recording PRIVATE d3d11 dxgi dwmapi ole32 windowsapp)

function(add_recorder_cli target)
    add_executable(${target} cli/main.cpp cli/control_channel.cpp)
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN WPSRECORDER_VERSION="${PROJECT_VERSION}")
    target_link_libraries(${target} PRIVATE wpsrecorder_recording advapi32 psapi)
    phase1_runtime(${target})
endfunction()

add_recorder_cli(wpsrecorder_cli)

find_program(QT_LRELEASE lrelease PATHS "${VCPKG_INSTALLED_ROOT}/tools/qt5/bin" NO_DEFAULT_PATH REQUIRED)
set(qt_chinese_catalog "${VCPKG_INSTALLED_ROOT}/share/qt5/translations/qtbase_zh_CN.qm")
if(NOT EXISTS "${qt_chinese_catalog}")
    message(FATAL_ERROR "Qt Simplified Chinese widget translations are missing")
endif()
set(app_chinese_catalog "${CMAKE_CURRENT_BINARY_DIR}/wpsrecorder_zh_CN.qm")
set(chinese_source "${CMAKE_CURRENT_SOURCE_DIR}/gui/wpsrecorder_zh_CN.ts")
add_custom_command(OUTPUT "${app_chinese_catalog}"
    COMMAND "${QT_LRELEASE}" "${chinese_source}" -qm "${app_chinese_catalog}"
    DEPENDS "${chinese_source}" VERBATIM)
configure_file(gui/translations.qrc.in gui-translations.qrc @ONLY)
qt5_add_resources(gui_translations "${CMAKE_CURRENT_BINARY_DIR}/gui-translations.qrc")

function(add_recorder_gui target)
    add_executable(${target} ${ARGN} gui/main_window.cpp gui/region_selector.cpp gui/editor_widget.cpp
        cli/control_channel.cpp ${gui_translations})
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(${target} PRIVATE wpsrecorder_recording advapi32 psapi)
    phase1_runtime(${target})
endfunction()
add_recorder_gui(wpsrecorder WIN32)
add_dependencies(wpsrecorder wpsrecorder_cli)

# Stage a portable Windows runtime in a new project-local installation directory.
file(REAL_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../work" project_work)
install(CODE "
    set(project_work \"${project_work}\")
    get_filename_component(stage_parent \"\${CMAKE_INSTALL_PREFIX}\" DIRECTORY)
    file(REAL_PATH \"\${stage_parent}\" stage_parent)
    cmake_path(IS_PREFIX project_work \"\${stage_parent}\" NORMALIZE inside_work)
    if(NOT inside_work OR NOT IS_DIRECTORY \"\${stage_parent}\" OR
       EXISTS \"\${CMAKE_INSTALL_PREFIX}\" OR IS_SYMLINK \"\${CMAKE_INSTALL_PREFIX}\" OR
       NOT \"\$ENV{DESTDIR}\" STREQUAL \"\")
        message(FATAL_ERROR \"Choose a new installation directory under project/work\")
    endif()
" COMPONENT Runtime)
install(TARGETS wpsrecorder wpsrecorder_cli RUNTIME DESTINATION bin COMPONENT Runtime)
set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
include(InstallRequiredSystemLibraries)
if(NOT CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
    message(FATAL_ERROR "Install the Visual C++ x64 redistributable build component to stage the runtime")
endif()
install(FILES ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} DESTINATION bin COMPONENT Runtime)
install(FILES "${FFMPEG_ROOT}/LICENSE.txt" DESTINATION licenses RENAME FFmpeg-LICENSE.txt COMPONENT Runtime)
install(FILES "${VCPKG_INSTALLED_ROOT}/share/qt5-base/copyright" DESTINATION licenses RENAME Qt-base-copyright.txt COMPONENT Runtime)
install(FILES "${VCPKG_INSTALLED_ROOT}/share/qt5-multimedia/copyright" DESTINATION licenses RENAME Qt-multimedia-copyright.txt COMPONENT Runtime)
install(FILES "${VCPKG_INSTALLED_ROOT}/share/qt5-translations/copyright" DESTINATION licenses RENAME Qt-translations-copyright.txt COMPONENT Runtime)
install(CODE "
    foreach(binary wpsrecorder.exe wpsrecorder_cli.exe)
        execute_process(COMMAND \"${Python3_EXECUTABLE}\" -B
            \"${CMAKE_CURRENT_SOURCE_DIR}/../tools/phase1/prepare_runtime.py\"
            --binary \"\${CMAKE_INSTALL_PREFIX}/bin/\${binary}\"
            --dumpbin \"${DUMPBIN_EXECUTABLE}\"
            --qt-prefix \"${VCPKG_INSTALLED_ROOT}\" --ffmpeg-root \"${FFMPEG_ROOT}\"
            COMMAND_ERROR_IS_FATAL ANY)
    endforeach()
" COMPONENT Runtime)

include(CTest)
if(BUILD_TESTING)
    add_recorder_cli(cli_test_driver)
    target_compile_definitions(cli_test_driver PRIVATE WPSRECORDER_TEST_CLI)
    add_recorder_gui(gui_test_driver)
    target_compile_definitions(gui_test_driver PRIVATE WPSRECORDER_TEST_GUI)
    add_dependencies(gui_test_driver cli_test_driver)
    add_custom_command(TARGET gui_test_driver POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${VCPKG_INSTALLED_ROOT}/plugins/platforms/qoffscreen.dll"
            "$<TARGET_FILE_DIR:gui_test_driver>/plugins/platforms/qoffscreen.dll"
        VERBATIM)

    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../tests" "${CMAKE_CURRENT_BINARY_DIR}/tests")
endif()
