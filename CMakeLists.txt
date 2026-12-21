cmake_minimum_required(VERSION 3.21)
project(CornellRoomOpenGL VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)

add_executable(CornellRoomOpenGL
    src/main.cpp
    src/MainWindow.cpp
    src/SceneWidget.cpp
    src/Camera.cpp
    src/Mesh.cpp
    src/Renderer.cpp
    include/MainWindow.h
    include/SceneWidget.h
    include/Camera.h
    include/Mesh.h
    include/Renderer.h
)

target_include_directories(CornellRoomOpenGL PRIVATE include)

target_link_libraries(CornellRoomOpenGL PRIVATE
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)

target_compile_definitions(CornellRoomOpenGL PRIVATE
    GL_GLEXT_PROTOTYPES
    SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
)

if(MINGW)
    target_compile_options(CornellRoomOpenGL PRIVATE -Wall -Wextra)
endif()