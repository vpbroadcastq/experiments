CMAKE_MINIMUM_REQUIRED(VERSION 3.25)
PROJECT(elgado VERSION 1.0 LANGUAGES CXX)

SET(CMAKE_CXX_STANDARD 26)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)
SET(CMAKE_CXX_EXTENSIONS OFF)
SET(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(elgado main.cpp utils.cpp sdmk2.cpp)

find_package(hidapi REQUIRED)

target_link_libraries(elgado PRIVATE hidapi::hidapi)

# Try to enable reflection
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(elgado PRIVATE -freflection)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(elgado PRIVATE -freflection-latest)
else()
    message(FATAL_ERROR "C++26 reflection is not configured for this compiler")
endif()


