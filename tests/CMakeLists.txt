find_package(GTest CONFIG REQUIRED)

add_executable(moji_unit_tests
    unit/app_test.cpp
    unit/config_test.cpp
    unit/dispatcher_test.cpp
    unit/json_test.cpp
    unit/middleware_test.cpp
    unit/parameter_test.cpp
    unit/request_test.cpp
    unit/response_test.cpp
    unit/router_test.cpp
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
