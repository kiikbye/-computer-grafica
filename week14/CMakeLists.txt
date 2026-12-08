add_executable(week14 main.cpp)
target_link_libraries(week14 PRIVATE common)
target_include_directories(week14 PRIVATE ${PROJECT_SOURCE_DIR}/external/stb)
target_compile_definitions(week14 PRIVATE ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
