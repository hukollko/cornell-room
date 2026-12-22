# Cornell Room - CPU Ray Tracing (Qt Widgets)

## Подход
Обратная трассировка лучей на CPU (Лекция 13, модель Уиттеда).
Рендер: QImage + QPainter в paintEvent (как в принятом примере ComputerGraphicsLab6).
Многопоточность по строкам через QtConcurrent::blockingMapped.

## Стек
Qt6 Widgets + Concurrent, C++17, CMake, AUTOMOC. Без OpenGL.

## Структура
- src/main.cpp - весь проект (сцены RayScene, виджет RenderWidget, окно MainWindow)
- CMakeLists.txt - сборка

## Баллы
[база] комната-куб 6 граней + объекты + точечный свет
[+1] второй куб; [+2] сферы (2 шт, другой вид)
[+2] зеркальность объектов (вкл/выкл)
[+2] прозрачность объектов (вкл/выкл)
[+1] зеркальная стена с выбором (ComboBox)
[+1] доп. источник света с позицией
Итого 13 баллов.

## Сборка
cmake -S . -B build -G 'MinGW Makefiles' -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_MAKE_PROGRAM=C:/msys64/ucrt64/bin/mingw32-make.exe
cmake --build build
