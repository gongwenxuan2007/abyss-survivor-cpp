cmake_minimum_required(VERSION 3.16)
project(AbyssSurvivor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# SFML 2.x 或 3.x 均可（3.x 的 CMake 组件名首字母大写）
find_package(SFML 2.5 QUIET COMPONENTS graphics window audio system)
if(NOT SFML_FOUND)
  find_package(SFML 3 REQUIRED COMPONENTS Graphics Window Audio System)
  set(SFML3 TRUE)
endif()

add_executable(AbyssSurvivor
    src/main.cpp
    src/data.cpp
    src/world.cpp
    src/logic.cpp
    src/render.cpp
    src/audio.cpp
)

target_include_directories(AbyssSurvivor PRIVATE include)
if(SFML3)
  target_compile_definitions(AbyssSurvivor PRIVATE SFML3)
  target_link_libraries(AbyssSurvivor PRIVATE SFML::Graphics SFML::Window SFML::Audio SFML::System)
else()
  target_link_libraries(AbyssSurvivor PRIVATE sfml-graphics sfml-window sfml-audio sfml-system)
endif()

if(MSVC)
  target_compile_options(AbyssSurvivor PRIVATE /W3 /utf-8)
else()
  target_compile_options(AbyssSurvivor PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
