#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include "Texture.hpp"
#include "Shader.hpp"

struct Material {
    glm::vec3 Ambient;
    glm::vec3 Diffuse;
    glm::vec3 Specular;
    float Shininess;
};

class Mesh {
public:
    Mesh(const char* objPath, const char* texturePath, Material material);
    ~Mesh();
    
    // Standardowe rysowanie pojedynczego obiektu
    void Draw(Shader& shader, int textureSlot = 0);
    
    // --- Metody do Instancingu (dla kwiatków) ---
    // 1. Konfiguracja bufora z macierzami (wywoływane raz)
    void SetupInstancing(const std::vector<glm::mat4>& matrices);
    
    // 2. Rysowanie wielu instancji naraz (wywoływane w pętli renderowania)
    void DrawInstanced(Shader& shader, int count, int textureSlot = 0);
    
    // Getters for transform logic
    glm::mat4 ModelMatrix;
    Material ObjectMaterial;

    // --- KLUCZOWA ZMIANA DLA FIZYKI / CHODZENIA ---
    // Przechowujemy wierzchołki publicznie, aby klasa CGround mogła sprawdzać wysokość terenu.
    // Domyślnie OpenGL po wysłaniu danych do GPU zapomina o nich na CPU, 
    // my musimy je zachować do obliczeń kolizji.
    std::vector<glm::vec3> vertices; 

private:
    GLuint VAO, VBO_pos, VBO_uv, VBO_norm;
    GLuint instanceVBO; // Bufor na macierze instancji
    Texture* meshTexture;
    unsigned int vertexCount;

    void SetupMesh(const std::vector<glm::vec3>& vertices, 
                   const std::vector<glm::vec2>& uvs, 
                   const std::vector<glm::vec3>& normals);
};