cmake_minimum_required(VERSION 3.10)
project(qclip VERSION 0.5.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Sql Network DBus X11Extras)
find_package(PkgConfig REQUIRED)
pkg_check_modules(X11_DEPS REQUIRED x11 xfixes xtst xcb)
pkg_check_modules(WAYLAND_DEPS REQUIRED wayland-client)
find_program(WAYLAND_SCANNER wayland-scanner REQUIRED)

set(WLR_DATA_CONTROL_XML "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/protocols/wlr-data-control-unstable-v1.xml")
set(WLR_DATA_CONTROL_H "${CMAKE_CURRENT_BINARY_DIR}/wlr-data-control-unstable-v1-client-protocol.h")
set(WLR_DATA_CONTROL_C "${CMAKE_CURRENT_BINARY_DIR}/wlr-data-control-unstable-v1-protocol.c")

add_custom_command(
    OUTPUT "${WLR_DATA_CONTROL_H}"
    COMMAND "${WAYLAND_SCANNER}" client-header "${WLR_DATA_CONTROL_XML}" "${WLR_DATA_CONTROL_H}"
    DEPENDS "${WLR_DATA_CONTROL_XML}"
    COMMENT "Generating wlr-data-control client header"
)

add_custom_command(
    OUTPUT "${WLR_DATA_CONTROL_C}"
    COMMAND "${WAYLAND_SCANNER}" private-code "${WLR_DATA_CONTROL_XML}" "${WLR_DATA_CONTROL_C}"
    DEPENDS "${WLR_DATA_CONTROL_XML}"
    COMMENT "Generating wlr-data-control protocol code"
)

set(PLASMA_SHELL_XML "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/protocols/plasma-shell.xml")
set(PLASMA_SHELL_H "${CMAKE_CURRENT_BINARY_DIR}/plasma-shell-client-protocol.h")
set(PLASMA_SHELL_C "${CMAKE_CURRENT_BINARY_DIR}/plasma-shell-protocol.c")

add_custom_command(
    OUTPUT "${PLASMA_SHELL_H}"
    COMMAND "${WAYLAND_SCANNER}" client-header "${PLASMA_SHELL_XML}" "${PLASMA_SHELL_H}"
    DEPENDS "${PLASMA_SHELL_XML}"
    COMMENT "Generating plasma-shell client header"
)

add_custom_command(
    OUTPUT "${PLASMA_SHELL_C}"
    COMMAND "${WAYLAND_SCANNER}" private-code "${PLASMA_SHELL_XML}" "${PLASMA_SHELL_C}"
    DEPENDS "${PLASMA_SHELL_XML}"
    COMMENT "Generating plasma-shell protocol code"
)

set(QCLIP_SOURCES
    src/main.cpp
    src/core/database.cpp
    src/core/settings.cpp
    src/core/clipboard_manager.cpp
    src/platform/x11_helper.cpp
    src/platform/global_hotkey.cpp
    src/platform/wayland_clipboard.cpp
    src/platform/wayland_window_helper.cpp
    src/platform/x11_clipboard_watcher.cpp
    src/ui/theme.cpp
    src/ui/modern_controls.cpp
    src/ui/toast_overlay.cpp
    src/ui/preview_popup.cpp
    src/ui/edge_dock_handle.cpp
    src/ui/clip_detail_dialog.cpp
    src/ui/clip_list_model.cpp
    src/ui/clip_item_delegate.cpp
    src/ui/main_window.cpp
    src/ui/settings_dialog.cpp
    "${WLR_DATA_CONTROL_C}"
    "${PLASMA_SHELL_C}"
)

set(QCLIP_HEADERS
    src/core/clip_item.h
    src/core/database.h
    src/core/settings.h
    src/core/clipboard_manager.h
    src/platform/x11_helper.h
    src/platform/global_hotkey.h
    src/platform/wayland_clipboard.h
    src/platform/wayland_window_helper.h
    src/platform/x11_clipboard_watcher.h
    src/platform/sound_player.h
    src/ui/theme.h
    src/ui/icons.h
    src/ui/modern_controls.h
    src/ui/toast_overlay.h
    src/ui/preview_popup.h
    src/ui/edge_dock_handle.h
    src/ui/clip_detail_dialog.h
    src/ui/app_icon.h
    src/ui/clip_list_model.h
    src/ui/clip_item_delegate.h
    src/ui/main_window.h
    src/ui/settings_dialog.h
    "${WLR_DATA_CONTROL_H}"
    "${PLASMA_SHELL_H}"
)

add_executable(qclip ${QCLIP_SOURCES} ${QCLIP_HEADERS})

target_include_directories(qclip PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}
    ${Qt5Gui_PRIVATE_INCLUDE_DIRS}
    ${X11_DEPS_INCLUDE_DIRS}
    ${WAYLAND_DEPS_INCLUDE_DIRS}
)

target_link_libraries(qclip PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Sql
    Qt5::Network
    Qt5::DBus
    Qt5::X11Extras
    ${X11_DEPS_LIBRARIES}
    ${WAYLAND_DEPS_LIBRARIES}
)

target_compile_options(qclip PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-Wall>
    $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
    $<$<COMPILE_LANGUAGE:CXX>:-Wno-unused-parameter>
)

target_compile_definitions(qclip PRIVATE
    QCLIP_VERSION="${PROJECT_VERSION}"
)

install(TARGETS qclip RUNTIME DESTINATION bin)
install(FILES packaging/qclip.desktop DESTINATION share/applications)
install(FILES packaging/qclip.svg DESTINATION share/icons/hicolor/scalable/apps)
