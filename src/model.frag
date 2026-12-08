#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D texture_diffuse1;

void main() {
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(vec3(0.6, 1.0, 0.8));

    // Ambient + Key Diffuse + Subtle Rim Fill
    float ambient = 0.25;
    float diff = max(dot(norm, lightDir), 0.0);
    float rim = max(dot(norm, normalize(vec3(-0.5, 0.3, -0.7))), 0.0) * 0.25;

    vec4 texColor = texture(texture_diffuse1, TexCoords);
    vec3 result = texColor.rgb * (ambient + diff + rim);

    FragColor = vec4(result, texColor.a);
}
