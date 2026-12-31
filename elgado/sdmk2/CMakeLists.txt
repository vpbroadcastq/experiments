

add_library(sdmk2 STATIC sdmk2.cpp utils.cpp)

target_compile_features(sdmk2 PUBLIC cxx_std_26)

# Try to enable reflection
#if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
#    target_compile_options(sdmk2 PRIVATE -freflection)
#elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
#    target_compile_options(sdmk2 PRIVATE -freflection-latest)
#else()
#    message(FATAL_ERROR "C++26 reflection is not configured for this compiler")
#endif()


find_package(hidapi REQUIRED)

target_link_libraries(sdmk2 PRIVATE hidapi::hidapi)

target_include_directories(sdmk2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()



