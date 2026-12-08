cmake_minimum_required(VERSION 3.16)
project(Museum C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GLFW, GLAD and GLM come from the DMET 502 course template, stb_image is a single header (external/)
file(GLOB SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_executable(Museum ${SOURCES} external/src/glad.c)
target_include_directories(Museum PRIVATE external/include)
target_link_libraries(Museum PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/external/lib/glfw3.lib opengl32 gdi32 user32 shell32)
target_compile_definitions(Museum PRIVATE _CRT_SECURE_NO_WARNINGS)
if (MSVC)
    target_compile_options(Museum PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W3>)
    set_property(TARGET Museum PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
endif()
# run from the project folder so shaders/ and assets/ are found
set_property(TARGET Museum PROPERTY VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
