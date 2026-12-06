cmake_minimum_required(VERSION 3.20)
project(Gravity_Sokoban LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

# [SIMPLIFIED] Added LevelData.cpp (ASCII maps) and Tests.cpp (self-checks)
# alongside core OOP classes so main.cpp and Level.cpp remain concise.
add_executable(Gravity_Sokoban
    Gravity_Sokoban/main.cpp
    Gravity_Sokoban/Tests.cpp
    Gravity_Sokoban/Vector2D.cpp
    Gravity_Sokoban/BoardObject.cpp
    Gravity_Sokoban/Wall.cpp
    Gravity_Sokoban/Box.cpp
    Gravity_Sokoban/Player.cpp
    Gravity_Sokoban/Door.cpp
    Gravity_Sokoban/LevelData.cpp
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

# Copy required SFML/MinGW runtime DLLs next to Gravity_Sokoban.exe on Windows
# so the executable runs directly without manually editing PATH.
if(WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL "3.21")
    add_custom_command(TARGET Gravity_Sokoban POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:Gravity_Sokoban>
            $<TARGET_FILE_DIR:Gravity_Sokoban>
        COMMAND_EXPAND_LISTS
    )
endif()
