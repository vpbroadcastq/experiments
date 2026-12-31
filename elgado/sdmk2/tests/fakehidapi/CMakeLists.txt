add_library(fakehidapi STATIC fakehidapi.cpp)
target_include_directories(fakehidapi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(fakehidapi PUBLIC $<COMPILE_ONLY:hidapi::hidapi>)
