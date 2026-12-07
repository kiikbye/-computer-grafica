add_executable(week14_srs main.cpp)
target_link_libraries(week14_srs PRIVATE common)
target_include_directories(week14_srs PRIVATE ${PROJECT_SOURCE_DIR}/external/stb)
target_compile_definitions(week14_srs PRIVATE ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets" LAB_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
