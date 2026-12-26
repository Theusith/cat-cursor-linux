cmake_minimum_required(VERSION 3.22)
project(catcursor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
add_compile_options(-Wall -Wextra)

find_package(Qt6 REQUIRED COMPONENTS Gui DBus OpenGL)
find_package(LayerShellQt REQUIRED)

# The cat itself: behaviour and shapes, with no Qt and nothing of Linux in it.
add_library(catcore STATIC
    src/core/Pose.cpp
    src/core/Rig.cpp
    src/core/Style.cpp
    src/core/Follower.cpp
)
target_include_directories(catcore PUBLIC src)

qt_add_executable(catcursor
    src/main.cpp
    src/Cat.cpp src/Cat.h
    src/CatRenderer.cpp src/CatRenderer.h
    src/CursorFeed.cpp src/CursorFeed.h
    src/MouseEars.cpp src/MouseEars.h
    src/Overlay.cpp src/Overlay.h
    src/Pointer.cpp src/Pointer.h
    src/Sheet.cpp src/Sheet.h
)
qt_add_resources(catcursor assets PREFIX "/" BASE src FILES src/cursor.js src/cat.vert src/cat.frag)
target_link_libraries(catcursor PRIVATE catcore Qt6::Gui Qt6::DBus Qt6::OpenGL LayerShellQt::Interface)

# For tests/run.sh: prints what the cat does for a scripted mouse.
add_executable(trace tests/trace.cpp)
target_link_libraries(trace PRIVATE catcore)

# For tests/run.sh too: clicks and scrolling, from made-up mouse events.
add_executable(ears_test tests/ears.cpp src/MouseEars.cpp src/MouseEars.h)
target_include_directories(ears_test PRIVATE src)
target_link_libraries(ears_test PRIVATE Qt6::DBus)
