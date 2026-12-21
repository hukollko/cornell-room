#version 330 core
in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uCameraPosition;
uniform vec3 uLight1Position;
uniform vec3 uLight1Color;
uniform vec3 uLight2Position;
uniform vec3 uLight2Color;

out vec4 FragColor;

vec3 calculateLight(vec3 lightPosition, vec3 lightColor,
                    vec3 N, vec3 V) {
    vec3 delta = lightPosition - vWorldPosition;
    float distanceToLight = length(delta);
    vec3 L = normalize(delta);
    vec3 R = reflect(-L,N);

    float attenuation =
        1.0 / (1.0 + 0.10*distanceToLight
                   + 0.045*distanceToLight*distanceToLight);

    float diffuse = max(dot(N,L),0.0);
    float specular = pow(max(dot(V,R),0.0),48.0);

    return lightColor * attenuation *
        (vColor * 0.85 * diffuse + vec3(0.22)*specular);
}

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPosition-vWorldPosition);

    if (dot(N,V) < 0.0) N = -N;

    vec3 ambient = vColor * 0.16;
    vec3 result = ambient;

    result += calculateLight(uLight1Position,uLight1Color,N,V);
    result += calculateLight(uLight2Position,uLight2Color,N,V);

    FragColor = vec4(result,1.0);
}