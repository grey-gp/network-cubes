cmake_minimum_required(VERSION 3.16)
project(hello_triangle)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL)
add_subdirectory(include/glm EXCLUDE_FROM_ALL)

include(FetchContent)
FetchContent_Declare(
    enet
    GIT_REPOSITORY https://github.com/zpl-c/enet
    GIT_TAG        v2.7.0 # Or use a specific release tag/commit hash
)
set(ENET_STATIC ON CACHE INTERNAL "")
set(ENET_SHARED OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(enet)

add_executable(hello_triangle
    main.cpp
    src/app.cpp
)
add_executable(server
    server.cpp
)

target_include_directories(hello_triangle PRIVATE src)
target_include_directories(server PRIVATE src)
target_link_libraries(hello_triangle PRIVATE SDL3::SDL3 glm::glm enet_static)
target_link_libraries(server PRIVATE SDL3::SDL3 glm::glm enet_static)
