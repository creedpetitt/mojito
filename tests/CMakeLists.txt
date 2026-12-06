find_package(GTest CONFIG REQUIRED)

add_executable(moji_unit_tests
)

target_include_directories(moji_unit_tests
    PRIVATE
        ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(moji_unit_tests
    PRIVATE
        moji::core
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(moji_unit_tests
    PROPERTIES
        LABELS unit
)

add_executable(moji_integration_tests
    integration/http_app_test.cpp
)

target_link_libraries(moji_integration_tests
    PRIVATE
        moji::core
        GTest::gtest_main
)

gtest_discover_tests(moji_integration_tests
    PROPERTIES
        LABELS integration
)
