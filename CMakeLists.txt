cmake_minimum_required(VERSION 3.10)
project(Breakout)

set(CMAKE_CXX_STANDARD 17)

include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${CMAKE_SOURCE_DIR}/raylib-5.0/src)
link_directories(${CMAKE_SOURCE_DIR}/raylib-5.0/src)

add_executable(breakout
    src/main.cpp
    src/Game.cpp
    src/Ball.cpp
    src/Brick.cpp
    src/Paddle.cpp
    src/PowerUp.cpp
    src/PowerUpFactory.cpp
    src/Particle.cpp
    src/ParticleSystem.cpp
    src/Config.cpp
    src/NetworkManager.cpp
)

find_path(ENET_INCLUDE_DIR enet/enet.h)
find_library(ENET_LIBRARY enet)

if (ENET_INCLUDE_DIR)
    target_include_directories(breakout PRIVATE ${ENET_INCLUDE_DIR})
endif()

target_link_libraries(breakout raylib GL m pthread dl rt X11)

if (ENET_LIBRARY)
    target_link_libraries(breakout ${ENET_LIBRARY})
endif()
