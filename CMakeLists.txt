cmake_minimum_required(VERSION 3.22)
project(blackholes)

set(CMAKE_CXX_STANDARD 17)
if (APPLE)
    set(CMAKE_CXX_FLAGS "-framework Cocoa -framework IOKit")
    # -framework OpenGL -framework CoreVideo
    add_compile_definitions(GL_SILENCE_DEPRECATION)
endif ()
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0")

include_directories(${PROJECT_SOURCE_DIR}/glad/include)
# include_directories(${PROJECT_SOURCE_DIR}/glfw-3.3.7.bin.MACOS/include)
# include_directories(${PROJECT_SOURCE_DIR}/includes)
include_directories(/opt/homebrew/include)
link_directories(/opt/homebrew/lib)

add_executable(blackholes main.cpp utils.h camera.h)
add_subdirectory(${PROJECT_SOURCE_DIR}/render)

# link_directories(${PROJECT_SOURCE_DIR}/glfw-3.3.7.bin.MACOS/lib-arm64)
add_subdirectory(${PROJECT_SOURCE_DIR}/glad/)
# target_link_libraries(blackholes ${PROJECT_SOURCE_DIR}/glfw-3.3.7.bin.MACOS/lib-arm64/libglfw3.a glad)
target_link_libraries(blackholes glfw glad)
