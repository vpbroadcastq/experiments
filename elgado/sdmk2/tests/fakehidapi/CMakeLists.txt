add_library(fakehidapi STATIC fakehidapi.cpp)
target_link_libraries(fakehidapi PRIVATE $<COMPILE_ONLY:hidapi::hidapi>)
