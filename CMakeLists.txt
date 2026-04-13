cmake_minimum_required(VERSION 3.10)
project(Breakout)

set(CMAKE_CXX_STANDARD 17)

include_directories(${CMAKE_SOURCE_DIR}/raylib-5.0/src)
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/src)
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
)

target_link_libraries(breakout raylib GL m pthread dl rt X11)