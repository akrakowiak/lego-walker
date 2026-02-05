#version 330 core
layout (location = 0) in vec4 inPosition;
layout (location = 1) in vec2 inUV;
// Instancing
layout (location = 3) in mat4 aInstanceMatrix;

uniform mat4 lightSpaceMatrix;
uniform mat4 matModel;
uniform bool isInstanced;
uniform float time;

out vec2 UV;

void main()
{
    mat4 currentModel = isInstanced ? aInstanceMatrix : matModel;
    vec4 worldPos = currentModel * inPosition;

    // Ta sama animacja co w głównym shaderze, żeby cień pasował do obiektu
    if(isInstanced && inUV.y > 0.5) {
        float sway = sin(time * 3.0 + worldPos.x * 0.5) * 0.15; 
        worldPos.x += sway;
        worldPos.z += sway * 0.5;
    }

    gl_Position = lightSpaceMatrix * worldPos;
    UV = inUV;
}