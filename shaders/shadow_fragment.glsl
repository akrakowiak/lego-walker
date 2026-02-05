#version 330 core

in vec2 UV;
uniform sampler2D diffuseTexture;

void main()
{
    // Pobierz kanał alpha tekstury
    float alpha = texture(diffuseTexture, UV).a;
    
    // Jeżeli fragment jest zbyt przezroczysty, odrzucamy go.
    // Dzięki temu cień będzie miał kształt kwiatka, a nie kwadratu (quadu).
    if(alpha < 0.5)
        discard;
        
    // Nie musimy nic wypisywać do outColor, 
    // OpenGL automatycznie zapisuje głębokość (gl_FragDepth).
}