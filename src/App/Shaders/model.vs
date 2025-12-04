#version 330 core

layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 texCoord;

uniform mat4 mvp;
uniform mat4 model;
uniform mat3 normalMatrix;

out vec3 fragPos;
out vec3 fragNormal;
out vec2 fragTexCoord;

uniform float morph_coef;
uniform vec3 sphere_pos;
uniform float r;

void main() {
    fragPos = vec3(model * vec4(pos, 1.0));
    fragNormal = normalMatrix * normal;
    fragTexCoord = texCoord;
    float k = r/length(pos - sphere_pos);
    vec3 fully_morphed_pos = pos * k;
    vec3 blend = mix(pos, fully_morphed_pos, morph_coef);
    gl_Position = mvp * vec4(blend, 1.0);
}
