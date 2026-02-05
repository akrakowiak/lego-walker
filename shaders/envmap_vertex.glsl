#version 330 core
layout(location = 0) in vec4 inPosition;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec3 inNormal;

uniform mat4 matProj;
uniform mat4 matView;
uniform mat4 matModel;

out vec2 UV;
out vec3 Normal;
out vec3 FragPos;

void main() {
    FragPos = vec3(matModel * inPosition);
    UV = inUV;
    Normal = mat3(transpose(inverse(matModel))) * inNormal;
    gl_Position = matProj * matView * vec4(FragPos, 1.0);
}