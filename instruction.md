# Project instructions — Cornell Room Qt

The active implementation is a Qt Widgets CPU ray tracer.
Do not reintroduce OpenGL, QOpenGLWidget, GLSL, VBO or VAO.
Render into QImage and display with QPainter.
Use C++17 and Qt6 Widgets only.
Keep all scene calculations on the CPU.
Before any bulk source rewrite, create a timestamped backup.
Build with MSYS2 UCRT64 Qt and Ninja.
Check native process exit codes after cmake and build commands.
Keep the work on the current feature branch; do not push to main without explicit approval.
