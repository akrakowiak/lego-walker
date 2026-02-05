#version 330 core
in vec4 FragPos;
in vec2 TexCoords;

uniform vec3 lightPos;
uniform float farPlane;
uniform sampler2D myTexture; // Tekstura obiektu

void main()
{
    // 1. Sprawdzenie przezroczystości
    // Pobieramy kolor z tekstury (slot 0 jest domyślnie ustawiony w Mesh::Draw)
    float alpha = texture(myTexture, TexCoords).a;
    
    // Jeśli piksel jest przezroczysty, nie zapisujemy go do mapy głębokości
    // (Dzięki temu światło przez niego przeniknie)
    if(alpha < 0.1)
        discard;

    // 2. Obliczanie głębokości liniowej
    float lightDistance = length(FragPos.xyz - lightPos);

    // Mapowanie do [0;1]
    lightDistance = lightDistance / farPlane;

    // Zapis
    gl_FragDepth = lightDistance;
}