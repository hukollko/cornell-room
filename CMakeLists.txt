cmake_minimum_required(VERSION 3.21)
project(CornellRoomQt VERSION 3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Concurrent)

add_executable(CornellRoomQt src/main.cpp)
target_link_libraries(CornellRoomQt PRIVATE Qt6::Widgets Qt6::Concurrent)

if(MINGW)
    target_compile_options(CornellRoomQt PRIVATE -Wall -Wextra)
endif()