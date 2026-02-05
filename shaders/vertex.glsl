#version 330 core

layout(location = 0) in vec4 inPosition;
layout(location = 1) in vec2 inUV;
layout(location = 2) in vec3 inNormal;
// Instancing zajmuje lokacje 3, 4, 5, 6
layout(location = 3) in mat4 aInstanceMatrix; 

uniform mat4 matProj;
uniform mat4 matView;
uniform mat4 matModel;
uniform mat4 lightSpaceMatrix;

uniform bool isInstanced; // Czy rysujemy instancje?
uniform float time;       // Czas do animacji wiatru

// === UNIFORMY DO PODŚWIETLANIA KOLIZJI ===
uniform vec3 playerPos;        // Pozycja gracza (world space)
uniform float collisionRadius; // Promień kolizji danego typu obiektu
uniform bool enableHighlight;  // Czy włączyć mechanizm (np. true dla kamieni, false dla trawy)

out vec4 Position;
out vec2 UV;
out vec3 Normal;
out vec4 FragPosLightSpace;

// Przekazujemy do Fragment Shadera informację, czy ten wierzchołek należy do obiektu kolidującego
out float vIsColliding; 

void main()
{
    // Wybór macierzy: instancja lub zwykły model
    mat4 currentModel = isInstanced ? aInstanceMatrix : matModel;
    
    vec4 worldPos = currentModel * inPosition;

    // --- Animacja wiatru na GPU ---
    // TYLKO dla instancji (rośliny) i TYLKO dla górnych wierzchołków
    // WARUNEK DODATKOWY: Wiatr działa tylko gdy collisionRadius < 0.75
    // (Drzewa mają 0.7, kwiatki nie kolidują, kamienie mają 0.8, monety nie są podświetlane)
    // To wyklucza kamienie (0.8) i monety z animacji wiatru
    if(isInstanced && inUV.y > 0.5 && collisionRadius < 0.75) {
        float sway = sin(time * 3.0 + worldPos.x * 0.5) * 0.15;
        worldPos.x += sway;
        worldPos.z += sway * 0.5;
    }
    
    // === OBLICZANIE KOLIZJI (PODŚWIETLENIE) ===
    vIsColliding = 0.0;
    
    // Sprawdzamy kolizję tylko jeśli to instancing i włączono podświetlanie (enableHighlight)
    if (isInstanced && enableHighlight) {
        // Pobieramy pozycję danej instancji z jej macierzy modelu (4. kolumna)
        vec3 instancePos = vec3(currentModel[3]);

        // Obliczamy dystans w płaszczyźnie XZ (ignorujemy różnicę wysokości dla uproszczenia)
        float dist = length(instancePos.xz - playerPos.xz);

        // Promień gracza (0.5) + Promień obiektu
        // Jeśli dystans jest mniejszy, uznajemy to za kolizję
        if (dist < (0.5 + collisionRadius)) {
            vIsColliding = 1.0;
        }
    }

    // Przypisanie wyjść
    Position = worldPos;
    UV = inUV;
    
    // Normalna (poprawne przeliczenie przy skalowaniu)
    Normal = mat3(transpose(inverse(currentModel))) * inNormal;
    
    // Cienie
    FragPosLightSpace = lightSpaceMatrix * Position;
    
    gl_Position = matProj * matView * Position;
}