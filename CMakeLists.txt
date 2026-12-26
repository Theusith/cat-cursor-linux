cmake_minimum_required(VERSION 3.22)
project(catcursor LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
add_compile_options(-Wall -Wextra)

find_package(Qt6 REQUIRED COMPONENTS Gui DBus OpenGL Widgets Multimedia)
find_package(LayerShellQt REQUIRED)

# The Wayland protocol that says when the mouse and the keyboard are at rest.
find_package(PkgConfig REQUIRED)
pkg_check_modules(WaylandClient REQUIRED IMPORTED_TARGET wayland-client)
pkg_get_variable(protocols wayland-protocols pkgdatadir)
find_program(WaylandScanner wayland-scanner REQUIRED)
set(idle_xml ${protocols}/staging/ext-idle-notify/ext-idle-notify-v1.xml)
set(idle_header ${CMAKE_CURRENT_BINARY_DIR}/ext-idle-notify-v1-client-protocol.h)
set(idle_code ${CMAKE_CURRENT_BINARY_DIR}/ext-idle-notify-v1-protocol.c)
add_custom_command(OUTPUT ${idle_header} COMMAND ${WaylandScanner} client-header ${idle_xml} ${idle_header} DEPENDS ${idle_xml} VERBATIM)
add_custom_command(OUTPUT ${idle_code} COMMAND ${WaylandScanner} private-code ${idle_xml} ${idle_code} DEPENDS ${idle_xml} VERBATIM)

# The cat itself: behaviour and shapes, with no Qt and nothing of Linux in it.
add_library(catcore STATIC
    src/core/Pose.cpp
    src/core/Toys.cpp
    src/core/Rig.cpp
    src/core/Style.cpp
    src/core/Follower.cpp
)
target_include_directories(catcore PUBLIC src)

qt_add_executable(catcursor
    src/main.cpp
    src/Activity.cpp src/Activity.h ${idle_header} ${idle_code}
    src/App.cpp src/App.h
    src/Cat.cpp src/Cat.h
    src/CatRenderer.cpp src/CatRenderer.h
    src/CursorFeed.cpp src/CursorFeed.h
    src/Effects.cpp src/Effects.h src/Scene.h
    src/ToyArt.cpp src/ToyArt.h
    src/KWinScript.cpp src/KWinScript.h src/LayerScreen.h
    src/Model.cpp src/Model.h
    src/MouseEars.cpp src/MouseEars.h
    src/Overlay.cpp src/Overlay.h
    src/Pointer.cpp src/Pointer.h
    src/Session.cpp src/Session.h
    src/Settings.cpp src/Settings.h
    src/Sheet.cpp src/Sheet.h
    src/Sounds.cpp src/Sounds.h
    src/Still.cpp src/Still.h
    src/Tray.cpp src/Tray.h
    src/Volume.cpp src/Volume.h src/Child.h
    src/Yarn.cpp src/Yarn.h
    src/ui/Studio.cpp src/ui/Studio.h
    src/ui/Widgets.cpp src/ui/Widgets.h
)
target_include_directories(catcursor PRIVATE ${CMAKE_CURRENT_BINARY_DIR})     # the generated protocol
qt_add_resources(catcursor assets PREFIX "/" BASE src FILES src/cursor.js src/keys.js src/cat.vert src/cat.frag)
# The sounds are the original app's own files.
file(GLOB sounds "${CMAKE_CURRENT_SOURCE_DIR}/Sounds/*.wav")
qt_add_resources(catcursor sounds PREFIX "/sounds" BASE "${CMAKE_CURRENT_SOURCE_DIR}/Sounds" FILES ${sounds})
target_link_libraries(catcursor PRIVATE catcore Qt6::Gui Qt6::DBus Qt6::OpenGL Qt6::Widgets Qt6::Multimedia LayerShellQt::Interface PkgConfig::WaylandClient)

# For tests/run.sh: prints what the cat does for a scripted mouse.
add_executable(trace tests/trace.cpp)
target_link_libraries(trace PRIVATE catcore)

# For tests/run.sh too: clicks and scrolling, from made-up mouse events.
add_executable(ears_test tests/ears.cpp src/MouseEars.cpp src/MouseEars.h)
target_include_directories(ears_test PRIVATE src)
target_link_libraries(ears_test PRIVATE Qt6::DBus)

# install.sh: the program and its entry in the application menu. The icon is drawn by the
# installed program itself.
include(GNUInstallDirs)
configure_file(catcursor.desktop.in catcursor.desktop @ONLY)
install(TARGETS catcursor DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/catcursor.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

