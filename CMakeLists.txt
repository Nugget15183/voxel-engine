cmake_minimum_required(VERSION 4.0)
project(voxel_engine)

set(CMAKE_CXX_STANDARD 20)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# dependencies
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(packages/glfw-3.5.1)
add_subdirectory(packages/glm)

add_library(glad STATIC packages/glad/src/glad.c)
target_include_directories(glad PUBLIC packages/glad/include)

# exec
add_executable(${PROJECT_NAME}
        src/main.cpp
        src/engine.cpp
        src/engine.h
        src/util.h
        src/stb_image.h
        src/terrain.cpp
        src/terrain.h
        src/worldgen.cpp
        src/worldgen.h
        src/phys.h
        src/FastNoise.cpp
        src/FastNoise.h
        src/phys.cpp
        src/phys.h
)

target_include_directories(${PROJECT_NAME} PRIVATE src)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw glad glm::glm)

add_custom_target(copy_resources ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/resources
        COMMENT "Copying resources"
)

add_dependencies(${PROJECT_NAME} copy_resources)