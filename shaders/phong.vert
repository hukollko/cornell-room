#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec3 aColor;

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec3 vColor;

void main() {
    vWorldPosition = aPosition;
    vNormal = normalize(aNormal);
    vColor = aColor;
    gl_Position = uProjection * uView * vec4(aPosition,1.0);
}