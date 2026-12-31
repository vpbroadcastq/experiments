
include(GoogleTest)

add_executable(tests main.cpp wstr_to_utf8.cpp)

find_package(GTest REQUIRED)
target_link_libraries(tests PRIVATE GTest::gtest sdmk2)

gtest_discover_tests(tests)


