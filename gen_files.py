import os

base = r"C:\Users\Hukollko\cornell-room-opengl"

# 1. CMakeLists.txt
cmake = """cmake_minimum_required(VERSION 3.16)
project(CornellRoomOpenGL VERSION 1.0 LANGUAGES CXX)
set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)
add_executable(CornellRoomOpenGL main.cpp)
target_link_libraries(CornellRoomOpenGL PRIVATE Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets)
"""
with open(os.path.join(base, "CMakeLists.txt"), "w", encoding="utf-8") as f:
    f.write(cmake)
print("[OK] CMakeLists.txt")

# 2. .gitignore
gitignore = """build/
*.exe
*.o
*.obj
*.user
.qtcreator/
*.autosave
*.cache
CMakeCache.txt
CMakeFiles/
Makefile
cmake_install.cmake
"""
with open(os.path.join(base, ".gitignore"), "w", encoding="utf-8") as f:
    f.write(gitignore)
print("[OK] .gitignore")

# 3. README.md
readme = """# Cornell Room - OpenGL
Индивидуальное задание по компьютерной графике.

## Стек
- Qt 6 + QOpenGLWidget
- OpenGL 3.3 Core
- VBO/VAO (лекция 17)
- Освещение Фонга (лекция 20)

## Баллы
- База (4): комната-куб, объект, свет
- +1: второй куб
- +2: сфера
- +2: зеркальность
- +2: прозрачность
- +1: зеркальная стена
- +1: доп. источник света

Итого: 13 баллов
"""
with open(os.path.join(base, "README.md"), "w", encoding="utf-8") as f:
    f.write(readme)
print("[OK] README.md")
