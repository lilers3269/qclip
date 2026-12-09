cmake_minimum_required(VERSION 3.10)
project(qclip VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Sql Network X11Extras)
find_package(PkgConfig REQUIRED)
pkg_check_modules(X11_DEPS REQUIRED x11 xfixes xtst xcb)

set(QCLIP_SOURCES
    src/main.cpp
    src/core/database.cpp
    src/core/settings.cpp
    src/core/clipboard_manager.cpp
    src/platform/x11_helper.cpp
    src/platform/global_hotkey.cpp
    src/ui/theme.cpp
    src/ui/clip_list_model.cpp
    src/ui/clip_item_delegate.cpp
    src/ui/main_window.cpp
    src/ui/settings_dialog.cpp
)

set(QCLIP_HEADERS
    src/core/clip_item.h
    src/core/database.h
    src/core/settings.h
    src/core/clipboard_manager.h
    src/platform/x11_helper.h
    src/platform/global_hotkey.h
    src/ui/theme.h
    src/ui/app_icon.h
    src/ui/clip_list_model.h
    src/ui/clip_item_delegate.h
    src/ui/main_window.h
    src/ui/settings_dialog.h
)

add_executable(qclip ${QCLIP_SOURCES} ${QCLIP_HEADERS})

target_include_directories(qclip PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${X11_DEPS_INCLUDE_DIRS}
)

target_link_libraries(qclip PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Sql
    Qt5::Network
    Qt5::X11Extras
    ${X11_DEPS_LIBRARIES}
)

target_compile_options(qclip PRIVATE
    -Wall
    -Wextra
    -Wno-unused-parameter
)

target_compile_definitions(qclip PRIVATE
    QCLIP_VERSION="${PROJECT_VERSION}"
)

install(TARGETS qclip RUNTIME DESTINATION bin)
install(FILES packaging/qclip.desktop DESTINATION share/applications)
install(FILES packaging/qclip.svg DESTINATION share/icons/hicolor/scalable/apps)
