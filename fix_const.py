import os
base = r"C:\Users\Hukollko\cornell-room-opengl"
with open(os.path.join(base,"main.cpp"),"r",encoding="utf-8") as f:
    code = f.read()

# Исправляем const float*
old = "float* p=&inst[i*20]; float* md=m.constData();"
new = "float* p=&inst[i*20]; const float* md=m.constData();"
code = code.replace(old, new)

with open(os.path.join(base,"main.cpp"),"w",encoding="utf-8") as f:
    f.write(code)
print("[OK] Fixed const float*")
