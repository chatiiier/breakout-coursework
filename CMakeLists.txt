cmake_minimum_required(VERSION 3.10)
project(Breakout)

set(CMAKE_CXX_STANDARD 17)

include_directories(${CMAKE_SOURCE_DIR}/raylib-5.0/src)
include_directories(${CMAKE_SOURCE_DIR}/include)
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
    src/ResourceManager.cpp
    src/PerformanceMonitor.cpp
    src/SpatialGrid.cpp
    src/BatchRenderer.cpp
)

target_link_libraries(breakout raylib GL m pthread dl rt X11)

# ---- Benchmark test ----
add_executable(test_benchmark
    tests/test_benchmark.cpp
    src/Brick.cpp
    src/SpatialGrid.cpp
)
target_link_libraries(test_benchmark raylib GL m pthread dl rt X11)

# ---- Existing unit tests ----
add_executable(test_collision tests/test_collision.cpp)
target_link_libraries(test_collision raylib GL m pthread dl rt X11)

add_executable(test_score tests/test_score.cpp)
target_link_libraries(test_score raylib GL m pthread dl rt X11)
