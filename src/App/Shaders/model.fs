#version 330 core

in vec3 fragPos;
in vec3 fragNormal;
in vec2 fragTexCoord;

uniform sampler2D diffuseTexture;
// uniform samplerCube skybox;
// uniform vec3 lightPos;
// uniform vec3 viewPos;
// uniform vec3 lightColor;

out vec4 FragColor;

void main() {
    vec4 texColor = texture(diffuseTexture, fragTexCoord);

    FragColor = vec4(texColor);
}
