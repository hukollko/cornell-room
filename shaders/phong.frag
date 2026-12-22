#version 330 core
in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uCameraPosition;
uniform vec3 uLight1Position;
uniform vec3 uLight1Color;
uniform vec3 uLight2Position;
uniform vec3 uLight2Color;
uniform vec3 uLight1Attenuation;
uniform vec3 uLight2Attenuation;
uniform float uMaterialAmbient;
uniform float uMaterialDiffuse;
uniform float uMaterialSpecular;
uniform float uShininess;
uniform float uReflectivity;
uniform float uOpacity;

out vec4 FragColor;

vec3 evaluateLight(vec3 lightPosition, vec3 lightColor,
                   vec3 terms, vec3 N, vec3 V) {
    vec3 delta = lightPosition-vWorldPosition;
    float dist = length(delta);
    vec3 L = normalize(delta);
    vec3 R = reflect(-L,N);
    float attenuation = 1.0/(terms.x+terms.y*dist+terms.z*dist*dist);
    float diff = max(dot(N,L),0.0);
    float spec = diff>0.0 ? pow(max(dot(V,R),0.0),uShininess) : 0.0;
    return lightColor*attenuation*
        (vColor*uMaterialDiffuse*diff+vec3(uMaterialSpecular*spec));
}

vec3 environmentColor(vec3 direction) {
    vec3 d = normalize(direction);
    vec3 upper = vec3(0.28,0.32,0.43);
    vec3 lower = vec3(0.12,0.13,0.16);
    vec3 env = mix(lower,upper,clamp(d.y*0.5+0.5,0.0,1.0));
    float redSide = smoothstep(0.35,0.95,-d.x);
    float blueSide = smoothstep(0.35,0.95,d.x);
    env = mix(env,vec3(0.55,0.08,0.06),redSide*0.55);
    env = mix(env,vec3(0.06,0.12,0.58),blueSide*0.55);
    return env;
}

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N=-N;
    vec3 V = normalize(uCameraPosition-vWorldPosition);
    vec3 result = vColor*uMaterialAmbient;
    result += evaluateLight(uLight1Position,uLight1Color,uLight1Attenuation,N,V);
    result += evaluateLight(uLight2Position,uLight2Color,uLight2Attenuation,N,V);

    vec3 reflected = environmentColor(reflect(-V,N));
    float fresnel = pow(1.0-max(dot(N,V),0.0),5.0);
    float reflectionAmount = clamp(uReflectivity+fresnel*0.18,0.0,1.0);
    result = mix(result,reflected,reflectionAmount);
    FragColor = vec4(result,uOpacity);
}
