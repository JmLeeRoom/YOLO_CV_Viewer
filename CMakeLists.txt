cmake_minimum_required(VERSION 3.16)
project(ai_viewer)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Source/execution charset UTF-8 — 한글 등 멀티바이트 UI 문자열 깨짐 방지 (client_develop §4)
if(MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

# Qt6 경로 자동 감지 (Windows, CMAKE_PREFIX_PATH에 Qt가 없을 때)
if(WIN32)
    set(_qt_found FALSE)
    if(CMAKE_PREFIX_PATH)
        foreach(_path ${CMAKE_PREFIX_PATH})
            if(EXISTS "${_path}/lib/cmake/Qt6/Qt6Config.cmake")
                set(_qt_found TRUE)
                break()
            endif()
        endforeach()
    endif()
    if(NOT _qt_found)
        file(GLOB _qt_versions "C:/Qt/6.*")
        foreach(_ver ${_qt_versions})
            if(IS_DIRECTORY ${_ver})
                foreach(_kit mingw_64 msvc2022_64 msvc2019_64)
                    set(_qt_try "${_ver}/${_kit}")
                    if(EXISTS "${_qt_try}/lib/cmake/Qt6/Qt6Config.cmake")
                        list(PREPEND CMAKE_PREFIX_PATH "${_qt_try}")
                        set(_qt_found TRUE)
                        message(STATUS "Qt6 found: ${_qt_try}")
                        break()
                    endif()
                endforeach()
                if(_qt_found)
                    break()
                endif()
            endif()
        endforeach()
    endif()
endif()

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Multimedia
        WebSockets
        Concurrent
        REQUIRED)

# ONNX Runtime (AI.md Phase 2: 로컬 추론). 프로젝트 내 onnxruntime 폴더를 기본으로 사용.
set(_default_ort_root "${CMAKE_CURRENT_SOURCE_DIR}/onnxruntime")
if(NOT EXISTS "${_default_ort_root}/include/onnxruntime_cxx_api.h")
    set(_default_ort_root "")
endif()
# 캐시가 비어 있으면 기본 경로 강제 적용(재구성 시 빈 값이 남아 있으면 기본값이 안 들어가는 문제 방지)
if((NOT ONNXRUNTIME_ROOT OR ONNXRUNTIME_ROOT STREQUAL "") AND _default_ort_root)
    set(ONNXRUNTIME_ROOT "${_default_ort_root}" CACHE PATH "ONNX Runtime root (폴더 안에 include/, lib/, bin/ 있어야 함)" FORCE)
endif()
set(ONNXRUNTIME_ROOT "${ONNXRUNTIME_ROOT}" CACHE PATH "ONNX Runtime root (폴더 안에 include/, lib/, bin/ 있어야 함)")
if(ONNXRUNTIME_ROOT)
    # 캐시에 NOTFOUND가 남아 있으면 find_*가 재검색하지 않으므로 비워서 재검색 유도
    unset(ONNXRUNTIME_INCLUDE_DIR CACHE)
    unset(ONNXRUNTIME_LIBRARY CACHE)
endif()
find_path(ONNXRUNTIME_INCLUDE_DIR NAMES onnxruntime_cxx_api.h
    HINTS ${ONNXRUNTIME_ROOT} ENV ONNXRUNTIME_ROOT
    PATH_SUFFIXES include)
# Windows: MSVC 빌드는 onnxruntime.lib, MinGW는 같은 폴더의 .lib 또는 별도 빌드 필요
find_library(ONNXRUNTIME_LIBRARY NAMES onnxruntime
    HINTS ${ONNXRUNTIME_ROOT} ENV ONNXRUNTIME_ROOT
    PATH_SUFFIXES lib lib/x64)
if(ONNXRUNTIME_INCLUDE_DIR AND ONNXRUNTIME_LIBRARY)
    set(HAVE_ONNXRUNTIME 1)
    message(STATUS "ONNX Runtime: ${ONNXRUNTIME_INCLUDE_DIR}, ${ONNXRUNTIME_LIBRARY}")
else()
    set(HAVE_ONNXRUNTIME 0)
    message(STATUS "ONNX Runtime not found; local inference (Tiny) disabled.")
    if(ONNXRUNTIME_ROOT)
        if(NOT EXISTS "${ONNXRUNTIME_ROOT}/include/onnxruntime_cxx_api.h")
            message(WARNING "ONNXRUNTIME_ROOT=${ONNXRUNTIME_ROOT} 인데 include/onnxruntime_cxx_api.h 없음. 압축 해제 경로가 맞는지 확인 (폴더 안에 include/, lib/ 있어야 함).")
        endif()
        if(NOT ONNXRUNTIME_LIBRARY)
            message(WARNING "ONNXRUNTIME_ROOT에 include만 있고 lib/가 없습니다. GitHub Releases에서 prebuilt를 받아 lib/와 bin/을 추가하세요: https://github.com/microsoft/onnxruntime/releases (예: onnxruntime-win-x64-1.23.2.zip 압축 해제 후 lib, bin 폴더를 이 경로에 복사). MinGW 사용 시 MSVC용 릴리즈는 링크가 안 될 수 있음 → vcpkg 또는 MSVC로 빌드.")
        endif()
    else()
        message(WARNING "로컬 추론(Tiny) 사용하려면: 프로젝트의 onnxruntime 폴더에 prebuilt lib/·bin/ 추가하거나, -DONNXRUNTIME_ROOT=<압축해제경로> 로 지정 후 재구성·재빌드.")
    endif()
endif()

add_executable(ai_viewer
        main.cpp
        MainWindow.cpp
        MainWindow.h

        # Common
        common/Types.h

        # Core (transport / placeholder, video decoder, controllers)
        core/TransportClient.h
        core/TransportClientPlaceholder.cpp
        core/TransportClientPlaceholder.h
        core/TransportClientWebSocket.cpp
        core/TransportClientWebSocket.h
        core/LocalVideoDecoder.cpp
        core/LocalVideoDecoder.h
        core/ConnectionController.cpp
        core/ConnectionController.h
        core/PlaybackController.cpp
        core/PlaybackController.h
        core/PlaybackCoordinator.cpp
        core/PlaybackCoordinator.h
        core/SourceController.cpp
        core/SourceController.h
        core/StreamSubscriptionClient.cpp
        core/StreamSubscriptionClient.h
        core/LogService.cpp
        core/LogService.h
        core/StatsService.cpp
        core/StatsService.h
        core/SettingsStore.cpp
        core/SettingsStore.h
        core/AutoInferenceController.cpp
        core/AutoInferenceController.h
        core/DetectionStore.cpp
        core/DetectionStore.h
        core/FrameDetectionStore.cpp
        core/FrameDetectionStore.h
        core/OverlaySettings.cpp
        core/OverlaySettings.h
        core/DetectionFilter.cpp
        core/DetectionFilter.h
        core/StatsModel.cpp
        core/StatsModel.h
        core/InferenceCoordinator.cpp
        core/InferenceCoordinator.h
        core/InferenceRequestBuilder.cpp
        core/InferenceRequestBuilder.h
        core/ServerMessageParser.cpp
        core/ServerMessageParser.h
        core/ProtocolConstants.h
        core/RemoteInferenceClient.cpp
        core/RemoteInferenceClient.h
        core/LocalInferenceEngine.h
        core/LocalInferenceOnnx.h
        core/LocalInferenceOnnx.cpp

        # Widgets - Core
        widgets/Viewport.cpp
        widgets/Viewport.h
        widgets/PlaybackBar.cpp
        widgets/PlaybackBar.h
        widgets/StatusBarManager.cpp
        widgets/StatusBarManager.h

        # Widgets - Panels (Right Dock)
        widgets/panels/ConnectionPanel.cpp
        widgets/panels/ConnectionPanel.h
        widgets/panels/InferencePanel.cpp
        widgets/panels/InferencePanel.h
        widgets/panels/FilterOverlayPanel.cpp
        widgets/panels/FilterOverlayPanel.h
        widgets/panels/SourcePanel.cpp
        widgets/panels/SourcePanel.h

        # Widgets - Tabs (Bottom Dock)
        widgets/tabs/ResultsTableWidget.cpp
        widgets/tabs/ResultsTableWidget.h
        widgets/tabs/LogWidget.cpp
        widgets/tabs/LogWidget.h
        widgets/tabs/StatsWidget.cpp
        widgets/tabs/StatsWidget.h

        # Models
        models/DetectionTableModel.cpp
        models/DetectionTableModel.h

        # Docks
        docks/DataManagementDock.cpp
        docks/DataManagementDock.h
        docks/RightDock.cpp
        docks/RightDock.h
        docks/BottomDock.cpp
        docks/BottomDock.h
)

target_include_directories(ai_viewer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
if(HAVE_ONNXRUNTIME)
    target_include_directories(ai_viewer PRIVATE ${ONNXRUNTIME_INCLUDE_DIR})
endif()

target_link_libraries(ai_viewer PRIVATE
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Multimedia
        Qt::WebSockets
        Qt::Concurrent
)
if(HAVE_ONNXRUNTIME)
    target_compile_definitions(ai_viewer PRIVATE HAVE_ONNXRUNTIME=1)
    target_link_libraries(ai_viewer PRIVATE ${ONNXRUNTIME_LIBRARY})
    # 실행 시 onnxruntime.dll 필요: Windows에서 bin 또는 lib 폴더의 DLL을 exe 옆으로 복사
    if(WIN32 AND ONNXRUNTIME_ROOT)
        set(_ort_dll "")
        if(EXISTS "${ONNXRUNTIME_ROOT}/bin/onnxruntime.dll")
            set(_ort_dll "${ONNXRUNTIME_ROOT}/bin/onnxruntime.dll")
        elseif(EXISTS "${ONNXRUNTIME_ROOT}/lib/onnxruntime.dll")
            set(_ort_dll "${ONNXRUNTIME_ROOT}/lib/onnxruntime.dll")
        elseif(EXISTS "${ONNXRUNTIME_ROOT}/lib/x64/onnxruntime.dll")
            set(_ort_dll "${ONNXRUNTIME_ROOT}/lib/x64/onnxruntime.dll")
        endif()
        if(_ort_dll)
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_ort_dll}"
                    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/onnxruntime.dll"
                COMMENT "Copy onnxruntime.dll to exe directory")
        endif()
    endif()
else()
    target_compile_definitions(ai_viewer PRIVATE HAVE_ONNXRUNTIME=0)
endif()

if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    # Qt bin 경로 (CMAKE_PREFIX_PATH가 리스트일 수 있음)
    list(GET CMAKE_PREFIX_PATH 0 _qt_prefix)
    set(_qt_bin "${_qt_prefix}/bin")
    if (NOT EXISTS "${_qt_bin}")
        set(_qt_bin "${_qt_prefix}/../bin")
    endif ()
    # windeployqt: exe에 필요한 Qt DLL·플러그인(platforms 등) 자동 복사
    find_program(WINDEPLOYQT_EXE windeployqt HINTS "${_qt_bin}" REQUIRED)
    # multimedia 플러그인(FFmpeg 백엔드 등)은 windeployqt가 미복사하는 경우가 있음 → 명시적 복사
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${WINDEPLOYQT_EXE}"
            --no-compiler-runtime
            "$<TARGET_FILE:${PROJECT_NAME}>"
            COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/multimedia"
            COMMAND ${CMAKE_COMMAND} -E copy_directory "${_qt_prefix}/plugins/multimedia" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/multimedia"
            COMMENT "Deploying Qt DLLs and plugins (windeployqt + multimedia/FFmpeg)")
endif ()

# ─── ServerMessageParser unit tests (Bemodule.md Phase 2) ───────────────────
enable_testing()
find_package(Qt6 COMPONENTS Test REQUIRED)
add_executable(parser_test
    test/ServerMessageParser_test.cpp
    core/ServerMessageParser.cpp
)
target_include_directories(parser_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(parser_test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME ServerMessageParser COMMAND parser_test)
