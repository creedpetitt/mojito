cmake_minimum_required(VERSION 3.21)
project(moji_example_04_static_files LANGUAGES CXX)

if(NOT TARGET moji::core)
  set(moji_BUILD_EXAMPLES OFF)
  add_subdirectory(../.. "${CMAKE_CURRENT_BINARY_DIR}/moji")
endif()

add_executable(04_static_files main.cpp)
target_link_libraries(04_static_files PRIVATE moji::core)

# Copy the ready-to-serve bundle beside the executable, including on rebuilds
# where only an asset changed. TARGET_FILE_DIR also handles multi-config builds.
add_custom_target(04_static_files_assets
  COMMAND "${CMAKE_COMMAND}" -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/public"
    "$<TARGET_FILE_DIR:04_static_files>/public"
  VERBATIM
)
add_dependencies(04_static_files 04_static_files_assets)
