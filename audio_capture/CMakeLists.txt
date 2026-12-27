cmake_minimum_required(VERSION 4.0)
project(audiocap VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(audiocap main.cpp)

find_package(PkgConfig REQUIRED)

pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET
    libpipewire-0.3
)

target_link_libraries(audiocap PRIVATE PkgConfig::PIPEWIRE)



