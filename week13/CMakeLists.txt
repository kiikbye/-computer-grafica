add_executable(week13 main.cpp)
target_link_libraries(week13 PRIVATE common)
target_include_directories(week13 PRIVATE ${PROJECT_SOURCE_DIR}/external/stb)
target_compile_definitions(week13 PRIVATE ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
