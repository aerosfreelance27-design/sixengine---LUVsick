#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBitangent;
layout (location = 5) in ivec4 aBoneIds;
layout (location = 6) in vec4 aWeights;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

const int MAX_BONES = 100;
const int MAX_BONE_INFLUENCE = 4;
uniform mat4 finalBonesMatrices[MAX_BONES];
uniform bool hasBones;

out vec2 TexCoords;
out vec3 Normal;
out vec3 FragPos;

void main() {
    vec4 totalPosition = vec4(aPos, 1.0);
    vec3 totalNormal = aNormal;

    if (hasBones && aBoneIds[0] != -1) {
        totalPosition = vec4(0.0);
        totalNormal = vec3(0.0);
        for (int i = 0; i < MAX_BONE_INFLUENCE; i++) {
            if (aBoneIds[i] == -1) continue;
            if (aBoneIds[i] >= MAX_BONES) {
                totalPosition = vec4(aPos, 1.0);
                totalNormal = aNormal;
                break;
            }
            vec4 localPosition = finalBonesMatrices[aBoneIds[i]] * vec4(aPos, 1.0);
            totalPosition += localPosition * aWeights[i];
            totalNormal += mat3(finalBonesMatrices[aBoneIds[i]]) * aNormal * aWeights[i];
        }
    }

    FragPos = vec3(model * totalPosition);
    Normal = mat3(transpose(inverse(model))) * totalNormal;
    TexCoords = aTexCoords;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}