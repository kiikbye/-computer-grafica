add_executable(week12 main.cpp)
target_link_libraries(week12 PRIVATE common)
target_include_directories(week12 PRIVATE ${PROJECT_SOURCE_DIR}/external/stb)
target_compile_definitions(week12 PRIVATE ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
