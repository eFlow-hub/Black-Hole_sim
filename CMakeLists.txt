cmake_minimum_required(VERSION 3.20)
project(buraco_negro)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)
find_package(glfw3  CONFIG REQUIRED)
find_package(GLEW   REQUIRED)
find_package(glm    CONFIG REQUIRED)

add_executable(buraco_negro main.cpp)

target_link_libraries(buraco_negro PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
)