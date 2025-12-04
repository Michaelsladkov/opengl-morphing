#version 330 core

in vec3 fragPos;
in vec3 fragNormal;
in vec2 fragTexCoord;

uniform sampler2D diffuseTexture;

struct BasicLight {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct DirectLight {
    vec3 direction;
    BasicLight base;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cut_off;
    float outer_cut_off;
    BasicLight base;
};

uniform DirectLight direct_light;
uniform SpotLight spot_light;
uniform vec3 view_pos;

out vec4 FragColor;

void main() {
    vec3 normal = normalize(fragNormal);
    vec3 view_dir = normalize(view_pos - fragPos);
    
    vec3 direct_light_dir = normalize(-direct_light.direction);
    vec3 spot_light_dir = normalize(spot_light.position - fragPos);
    
    vec3 ambient = direct_light.base.ambient + spot_light.base.ambient;
    
    float direct_diff = max(dot(normal, direct_light_dir), 0.0);

    float spot_theta = dot(spot_light_dir, normalize(-spot_light.direction));
    float epsilon = spot_light.cut_off - spot_light.outer_cut_off;
    float intensity = clamp((spot_theta - spot_light.outer_cut_off) / epsilon, 0.0, 1.0);
    float spot_diff = max(dot(normal, spot_light_dir), 0.0);

    vec3 diffuse = direct_diff * direct_light.base.diffuse + spot_diff * intensity * spot_light.base.diffuse;
    
    vec3 direct_reflect_dir = reflect(direct_light_dir, normal);
    float direct_spec = pow(max(dot(view_dir, direct_reflect_dir), 0.0), 32.0);
    vec3 spot_reflect_dir = reflect(spot_light_dir, normal);
    float spot_spec = pow(max(dot(view_dir, spot_reflect_dir), 0.0), 32);
    vec3 specular = direct_light.base.specular * direct_spec + spot_light.base.specular * spot_spec * intensity;
    
    vec4 texColor = texture(diffuseTexture, fragTexCoord);
    
    vec3 result = (ambient + diffuse + specular) * texColor.rgb;
    FragColor = vec4(result, texColor.a);
}