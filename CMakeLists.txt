cmake_minimum_required(VERSION 3.16)
project(CoreRelay LANGUAGES C CXX)

option(RELAY_BUILD_WINDOW "Build the raylib window" ON)
set(RELAY_RAYLIB_SOURCE_DIR "" CACHE PATH "Optional path to an unpacked raylib source tree")

# Instructor helpers (training map, support placement, replay validation).
add_library(relay_support STATIC src/relay_support.cpp)
target_include_directories(relay_support PUBLIC include)
target_compile_features(relay_support PUBLIC cxx_std_17)

# Our simulation code. No raylib in here.
set(RELAY_CORE_SOURCES src/relay_core.cpp src/maze.cpp src/generator.cpp)
list(APPEND RELAY_CORE_SOURCES src/game.cpp)
add_library(relay_core STATIC ${RELAY_CORE_SOURCES})
target_link_libraries(relay_core PUBLIC relay_support)

# Console checks (no raylib needed).
enable_testing()
set(RELAY_CHECKS task1_check task2_check task3_check task4_traces task5_check task6_check)
list(APPEND RELAY_CHECKS task8_check)
list(APPEND RELAY_CHECKS task9_check)
list(APPEND RELAY_CHECKS task10_check)
foreach(check ${RELAY_CHECKS})
    add_executable(${check} tests/${check}.cpp)
    target_link_libraries(${check} PRIVATE relay_core)
    add_test(NAME ${check} COMMAND ${check} 12345)
endforeach()

if(RELAY_BUILD_WINDOW)
    if(RELAY_RAYLIB_SOURCE_DIR)
        set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
        add_subdirectory("${RELAY_RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib")
    else()
        find_package(raylib CONFIG REQUIRED)
    endif()
    add_executable(core_relay src/main.cpp src/ui.cpp)
    add_executable(warmup src/warmup.cpp)
    target_link_libraries(warmup PRIVATE raylib)
    target_link_libraries(core_relay PRIVATE relay_support relay_core raylib)
endif()
