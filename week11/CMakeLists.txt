add_executable(week11 main.cpp)
target_link_libraries(week11 PRIVATE common)
target_include_directories(week11 PRIVATE ${PROJECT_SOURCE_DIR}/external/stb)
target_compile_definitions(week11 PRIVATE ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
