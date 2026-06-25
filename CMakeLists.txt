cmake_minimum_required(VERSION 3.12)
project(TerrainEditor VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

file(GLOB src configure_depends "*.h" "*.cpp" "${CMAKE_CURRENT_LIST_DIR}/Engine/*.h" "${CMAKE_CURRENT_LIST_DIR}/Engine/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/Engine/*.c" "${CMAKE_CURRENT_LIST_DIR}/Engine/Components/*.h" "${CMAKE_CURRENT_LIST_DIR}/Engine/Components/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/Engine/imgui/*.h" "${CMAKE_CURRENT_LIST_DIR}/Engine/imgui/*.cpp" )

add_executable(TerrainEditor ${src})

target_include_directories(TerrainEditor PUBLIC                          
                           "${PROJECT_BINARY_DIR}",
                           "${CMAKE_CURRENT_LIST_DIR}/includes",
                           "${CMAKE_CURRENT_LIST_DIR}/Engine",
                           "${CMAKE_CURRENT_LIST_DIR}/Engine/Components",
                           "${CMAKE_CURRENT_LIST_DIR}/Engine/imgui"
                           )

target_link_libraries(TerrainEditor  
    "${CMAKE_CURRENT_LIST_DIR}/lib/SDL3.lib" 
    "${CMAKE_CURRENT_LIST_DIR}/lib/assimp-vc143-mt.lib" 
    "${CMAKE_CURRENT_LIST_DIR}/lib/unit.lib" 
)

target_compile_options(TerrainEditor PRIVATE /EHsc /nologo /DEBUG )
