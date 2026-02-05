#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "../graphics/Mesh.hpp"

class CGround {
public:
    // Konstruktor przyjmuje wskaźnik na istniejący Mesh podłogi
    CGround(Mesh* mesh) : meshPtr(mesh) {}

    // Funkcja obliczająca wysokość w punkcie (X, Z)
    // point: współrzędne X, Z w świecie
    // viewerY: aktualna wysokość gracza (żeby wiedzieć, na którym jest piętrze)
    float getAltitute(glm::vec2 point, float viewerY) {
        // Pobieramy wierzchołki bezpośrednio z Mesha
        // (Wymaga, aby pole 'vertices' w Mesh.hpp było publiczne!)
        const auto& Vertices = meshPtr->vertices;

        float bestHeight = -99999.0f; // Domyślnie "brak podłogi"
        bool foundFloor = false;

        // Margines wchodzenia pod górę (np. na schody). 
        // Gracz może wejść na coś, co jest maksymalnie 1.0 jednostkę wyżej niż jego obecna pozycja.
        float stepHeight = 1.0f; 

        // Przechodzimy po wszystkich trójkątach w siatce
        for (size_t i = 0; i < Vertices.size(); i += 3) {
            // Zabezpieczenie przed wyjściem poza zakres
            if (i + 2 >= Vertices.size()) break;

            glm::vec3 p1 = Vertices[i];
            glm::vec3 p2 = Vertices[i + 1];
            glm::vec3 p3 = Vertices[i + 2];

            // --- Obliczenia współrzędnych barycentrycznych (Rzut na płaszczyznę XZ) ---
            float det = (p2.z - p3.z) * (p1.x - p3.x) + (p3.x - p2.x) * (p1.z - p3.z);
            
            // Unikamy dzielenia przez zero (zdegenerowane trójkąty)
            if (det == 0.0f) continue;

            float l1 = ((p2.z - p3.z) * (point.x - p3.x) + (p3.x - p2.x) * (point.y - p3.z)) / det;
            float l2 = ((p3.z - p1.z) * (point.x - p3.x) + (p1.x - p3.x) * (point.y - p3.z)) / det;
            float l3 = 1.0f - l1 - l2;

            // Sprawdzamy, czy punkt leży wewnątrz tego trójkąta
            if (l1 >= 0.0f && l1 <= 1.0f && 
                l2 >= 0.0f && l2 <= 1.0f && 
                l3 >= 0.0f && l3 <= 1.0f) {
                
                // Jeśli trafiliśmy w trójkąt, interpolujemy wysokość (Y) w tym punkcie
                float currentH = l1 * p1.y + l2 * p2.y + l3 * p3.y;

                // --- LOGIKA PIĘTER ---
                // Szukamy podłogi, która jest:
                // 1. Poniżej gracza (lub lekko powyżej, jeśli wchodzi na stopień - viewerY + stepHeight)
                // 2. Wyżej niż dotychczas znaleziona najlepsza podłoga (bestHeight) - czyli "najbliższa" stopom
                if (currentH <= (viewerY + stepHeight) && currentH > bestHeight) {
                    bestHeight = currentH;
                    foundFloor = true;
                }
            }
        }
        
        // Zwracamy znalezioną wysokość lub wartość błędu
        if (foundFloor) return bestHeight;
        return -99999.0f;
    }

private:
    Mesh* meshPtr;
};