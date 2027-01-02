
include(GoogleTest)
add_subdirectory(fakehidapi)

add_executable(tests
    main.cpp
    wstr_to_utf8.cpp
    open.cpp
    device_strings.cpp
    read.cpp
    getter_feature_reports.cpp
    setter_feature_reports.cpp
    set_background.cpp
    utils.cpp
)

find_package(GTest REQUIRED)
target_link_libraries(tests PRIVATE GTest::gtest sdmk2 fakehidapi)

gtest_discover_tests(tests)


