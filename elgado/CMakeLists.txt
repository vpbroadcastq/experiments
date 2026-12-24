cmake_minimum_required(VERSION 4.0)
project(sdmk2 VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)



# The library
add_subdirectory(sdmk2)

# Unit tests
add_subdirectory(tests)

# The demo exe
add_subdirectory(demo)


include(CTest)
enable_testing()


