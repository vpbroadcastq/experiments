
include(GoogleTest)

add_executable(tests main.cpp)

find_package(GTest REQUIRED)
target_link_libraries(tests PRIVATE GTest::gtest sdmk2)

gtest_discover_tests(tests)


