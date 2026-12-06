cmake_minimum_required(VERSION 3.20)
project(Gravity_Sokoban LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

# UPDATED EXECUTABLE SOURCES TO INCLUDE DOOR CLASS FOR Z-AXIS LEVEL TRANSITIONS
# How & Why:
# Added Door.cpp alongside SpriteAssets.cpp, Player.cpp, and Level.cpp so
# the locked/unlocked door object linking Level 1 (Z0) and Level 2 (Z1) is
# compiled and linked into Gravity_Sokoban.
add_executable(Gravity_Sokoban
    Gravity_Sokoban/main.cpp
    Gravity_Sokoban/Vector2D.cpp
    Gravity_Sokoban/BoardObject.cpp
    Gravity_Sokoban/Wall.cpp
    Gravity_Sokoban/Box.cpp
    Gravity_Sokoban/Player.cpp
    Gravity_Sokoban/Door.cpp
    Gravity_Sokoban/Level.cpp
    Gravity_Sokoban/SpriteAssets.cpp
)

target_include_directories(Gravity_Sokoban PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Gravity_Sokoban
)

target_link_libraries(Gravity_Sokoban PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)

if(MINGW OR CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(Gravity_Sokoban PRIVATE -Wall -Wextra -Wpedantic)
endif()
