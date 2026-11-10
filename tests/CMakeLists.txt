add_executable(dependency_tests phase1/dependency_tests.cpp)
target_link_libraries(dependency_tests PRIVATE phase1_dependencies GTest::gtest_main)
set_target_properties(dependency_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(dependency_tests)
add_test(NAME phase1.native_dependencies COMMAND dependency_tests)

add_test(NAME phase1.build_and_formats
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/phase1/test_build_contract.py"
        --build-dir "${CMAKE_BINARY_DIR}" --ffmpeg-root "${FFMPEG_ROOT}"
        --qt-prefix "${VCPKG_INSTALLED_ROOT}"
        --media-dir "${CMAKE_SOURCE_DIR}/../work/runs/phase1/media")
set_tests_properties(phase1.native_dependencies phase1.build_and_formats PROPERTIES TIMEOUT 120)

add_executable(qt_playback_probe phase1/qt_playback_probe.cpp)
target_link_libraries(qt_playback_probe PRIVATE phase1_dependencies)
set_target_properties(qt_playback_probe PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(qt_playback_probe)

add_executable(ffmpeg_decode_probe phase1/ffmpeg_decode_probe.cpp)
target_link_libraries(ffmpeg_decode_probe PRIVATE phase1_dependencies)
set_target_properties(ffmpeg_decode_probe PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(ffmpeg_decode_probe)

add_test(NAME phase1.dependency_lock_selection
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/phase1/test_lock_selection.py"
        --build-dir "${CMAKE_BINARY_DIR}" --ffmpeg-root "${FFMPEG_ROOT}"
        --qt-prefix "${VCPKG_INSTALLED_ROOT}")
set_tests_properties(phase1.dependency_lock_selection PROPERTIES TIMEOUT 90)

add_executable(foundation_tests unit/options_test.cpp unit/session_test.cpp unit/output_file_test.cpp unit/timeline_test.cpp unit/coordinates_test.cpp unit/settings_test.cpp unit/edit_ranges_test.cpp)
target_link_libraries(foundation_tests PRIVATE wpsrecorder_recording GTest::gtest_main)
set_target_properties(foundation_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(foundation_tests)
file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/../work/runs/phase2")
add_test(NAME phase2.foundation COMMAND foundation_tests
    "--gtest_output=xml:${CMAKE_SOURCE_DIR}/../work/runs/phase2/foundation-tests.xml")
set_tests_properties(phase2.foundation PROPERTIES TIMEOUT 120 WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/../work/runs/phase2")

add_executable(recording_probe integration/recording_probe.cpp)
target_link_libraries(recording_probe PRIVATE wpsrecorder_recording)
set_target_properties(recording_probe PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(recording_probe)
add_test(NAME phase3.synthetic_mp4
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_recording.py"
        "$<TARGET_FILE:recording_probe>" "${FFMPEG_ROOT}" "${CMAKE_SOURCE_DIR}/../work/runs/phase3/recording")
set_tests_properties(phase3.synthetic_mp4 PROPERTIES TIMEOUT 180)


add_executable(capture_probe integration/capture_probe.cpp integration/capture_window.cpp)
target_link_libraries(capture_probe PRIVATE wpsrecorder_recording dwmapi windowsapp winmm)
target_include_directories(capture_probe PRIVATE "${CPPWINRT_INCLUDE}")
target_compile_definitions(capture_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
set_target_properties(capture_probe PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(capture_probe)
add_test(NAME phase3.wgc_test_window
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_capture.py"
        "$<TARGET_FILE:capture_probe>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase3/capture")
set_tests_properties(phase3.wgc_test_window PROPERTIES TIMEOUT 35)


add_test(NAME phase3.cli_contract
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/contract/test_cli.py"
        "$<TARGET_FILE:wpsrecorder_cli>" "$<TARGET_FILE:cli_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase3/cli")
set_tests_properties(phase3.cli_contract PROPERTIES TIMEOUT 120)

add_test(NAME phase4.audio_timeline
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_audio.py"
        "$<TARGET_FILE:cli_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase4/audio")
set_tests_properties(phase4.audio_timeline PROPERTIES TIMEOUT 100)

add_test(NAME phase4.gui_session
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_gui_session.py"
        "$<TARGET_FILE:gui_test_driver>" "$<TARGET_FILE:cli_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase4/gui")
set_tests_properties(phase4.gui_session PROPERTIES TIMEOUT 50)

add_test(NAME phase5.capture_scope
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_scope.py"
        "$<TARGET_FILE:cli_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase5/scope")
set_tests_properties(phase5.capture_scope PROPERTIES TIMEOUT 65)

add_executable(media_test_driver integration/media_driver.cpp)
target_link_libraries(media_test_driver PRIVATE wpsrecorder_recording)
set_target_properties(media_test_driver PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(media_test_driver)

add_test(NAME phase6.formats
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_formats.py"
        "$<TARGET_FILE:cli_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/formats" --media "$<TARGET_FILE:media_test_driver>")
set_tests_properties(phase6.formats PROPERTIES TIMEOUT 100 FIXTURES_SETUP phase6_media)

add_test(NAME phase6.editing
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_editing.py"
        "$<TARGET_FILE:media_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase6/editing")
set_tests_properties(phase6.editing PROPERTIES TIMEOUT 80)

add_executable(playback_test_driver integration/playback_driver.cpp)
target_link_libraries(playback_test_driver PRIVATE wpsrecorder_recording)
set_target_properties(playback_test_driver PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
phase1_runtime(playback_test_driver)

add_test(NAME phase6.playback
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_player.py"
        "$<TARGET_FILE:playback_test_driver>" "$<TARGET_FILE:gui_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/formats"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase6/playback.json")
set_tests_properties(phase6.playback PROPERTIES TIMEOUT 45 FIXTURES_REQUIRED phase6_media)

add_test(NAME phase7.failures
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_failures.py"
        "$<TARGET_FILE:cli_test_driver>" "${FFMPEG_ROOT}"
        "${CMAKE_SOURCE_DIR}/../work/runs/phase7/failures")
set_tests_properties(phase7.failures PROPERTIES TIMEOUT 80)

add_test(NAME phase8.gui_settings
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_settings_restart.py"
        "$<TARGET_FILE:gui_test_driver>" "${CMAKE_SOURCE_DIR}/../work/runs/phase8/settings")
set_tests_properties(phase8.gui_settings PROPERTIES TIMEOUT 25)

add_test(NAME phase8.sync_calibration
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/integration/test_sync_calibration.py")
set_tests_properties(phase8.sync_calibration PROPERTIES TIMEOUT 10)
