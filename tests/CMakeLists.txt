cmake_minimum_required(VERSION 4.0)
add_executable(lab1_tests
        test_assets_manager.cpp
)

target_link_libraries(lab1_tests
        core
        GTest::gtest_main
)

target_include_directories(lab1_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/src/core
)

include(GoogleTest)
gtest_discover_tests(lab1_tests)