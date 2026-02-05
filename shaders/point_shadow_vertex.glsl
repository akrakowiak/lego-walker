#version 330 core
layout (location = 0) in vec4 aPos;
layout (location = 1) in vec2 aTexCoords;
layout (location = 3) in mat4 aInstanceMatrix;

uniform mat4 matModel;
uniform mat4 lightSpaceMatrix;
uniform bool isInstanced;
uniform float time;
uniform float collisionRadius; // Dodany uniform

out vec4 FragPos;
out vec2 TexCoords;

void main()
{
    mat4 currentModel = isInstanced ? aInstanceMatrix : matModel;
    vec4 worldPos = currentModel * aPos;

    // Animacja wiatru TYLKO dla obiektów z małym collisionRadius
    // (drzewa: 0.7, kwiatki: brak kolizji, kamienie: 0.8, monety: brak podświetlenia)
    if(isInstanced && aTexCoords.y > 0.5 && collisionRadius < 0.75) {
        float sway = sin(time * 3.0 + worldPos.x * 0.5) * 0.15; 
        worldPos.x += sway;
        worldPos.z += sway * 0.5;
    }

    FragPos = worldPos;
    TexCoords = aTexCoords;
    gl_Position = lightSpaceMatrix * FragPos;
}