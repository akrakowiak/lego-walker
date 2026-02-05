#include "Mesh.hpp"
#include "../utils/objloader.hpp"
#include <iostream>

Mesh::Mesh(const char* objPath, const char* texturePath, Material material) 
    : ModelMatrix(1.0f), ObjectMaterial(material), instanceVBO(0)
{
    // Zmienne pomocnicze na UV i Normals (nie potrzebujemy ich trzymać w klasie po załadowaniu do GPU)
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    // Ładujemy dane bezpośrednio do pola klasy 'vertices'
    // Dzięki temu są one dostępne dla logiki kolizji/terenu przez całe życie obiektu
    if (!loadOBJ(objPath, this->vertices, uvs, normals)) {
        std::cerr << "Failed to load model: " << objPath << std::endl;
    }
    vertexCount = this->vertices.size();
    
    meshTexture = new Texture(texturePath);
    
    // Wysyłamy dane do GPU
    SetupMesh(this->vertices, uvs, normals);
}

Mesh::~Mesh() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO_pos);
    glDeleteBuffers(1, &VBO_uv);
    glDeleteBuffers(1, &VBO_norm);
    
    // Czyszczenie bufora instancji, jeśli został utworzony
    if (instanceVBO != 0) {
        glDeleteBuffers(1, &instanceVBO);
    }
    
    delete meshTexture;
}

void Mesh::SetupMesh(const std::vector<glm::vec3>& v, const std::vector<glm::vec2>& uv, const std::vector<glm::vec3>& n) {
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    // 0. Positions
    glGenBuffers(1, &VBO_pos);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_pos);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(glm::vec3), &v[0], GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(0);

    // 1. UVs
    glGenBuffers(1, &VBO_uv);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_uv);
    glBufferData(GL_ARRAY_BUFFER, uv.size() * sizeof(glm::vec2), &uv[0], GL_STATIC_DRAW);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(1);

    // 2. Normals
    glGenBuffers(1, &VBO_norm);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_norm);
    glBufferData(GL_ARRAY_BUFFER, n.size() * sizeof(glm::vec3), &n[0], GL_STATIC_DRAW);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Mesh::Draw(Shader& shader, int textureSlot) {
    // Send Material Uniforms
    shader.SetVec3("myMaterial.Ambient", ObjectMaterial.Ambient);
    shader.SetVec3("myMaterial.Diffuse", ObjectMaterial.Diffuse);
    shader.SetVec3("myMaterial.Specular", ObjectMaterial.Specular);
    shader.SetFloat("myMaterial.Shininess", ObjectMaterial.Shininess);
    
    // Standardowy draw call używa pojedynczej macierzy Model
    shader.SetMat4("matModel", ModelMatrix);
    // Upewniamy się, że shader wie, że to NIE jest instancing
    shader.SetBool("isInstanced", false); 

    // Bind Texture
    meshTexture->Bind(textureSlot);
    shader.SetInt("myTexture", textureSlot);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

// --- Implementacja Instancingu ---

void Mesh::SetupInstancing(const std::vector<glm::mat4>& matrices) {
    glBindVertexArray(VAO);

    // --- POPRAWKA: Usuwamy stary bufor, jeśli istnieje, przed utworzeniem nowego ---
    // Zapobiega to wyciekowi pamięci przy przełączaniu scen (RegenerateVegetation)
    if (instanceVBO != 0) {
        glDeleteBuffers(1, &instanceVBO);
        instanceVBO = 0;
    }
    // -------------------------------------------------------------------------------

    glGenBuffers(1, &instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, matrices.size() * sizeof(glm::mat4), &matrices[0], GL_STATIC_DRAW);

    // Macierz mat4 w GLSL zajmuje 4 sloty atrybutów (4 x vec4). 
    // Ponieważ atrybuty 0, 1, 2 są zajęte przez wierzchołki, używamy 3, 4, 5, 6.
    std::size_t vec4Size = sizeof(glm::vec4);

    for(int i = 0; i < 4; i++) {
        glEnableVertexAttribArray(3 + i);
        // Wskaźnik z przesunięciem (offsetem)
        glVertexAttribPointer(3 + i, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(i * vec4Size));
        // Kluczowe: VertexAttribDivisor = 1 oznacza, że te dane zmieniają się co 1 INSTANCJĘ, a nie co wierzchołek.
        glVertexAttribDivisor(3 + i, 1); 
    }

    glBindVertexArray(0);
}

void Mesh::DrawInstanced(Shader& shader, int count, int textureSlot) {
    // Jeśli nie ma co rysować, wychodzimy (zabezpieczenie)
    if (count == 0) return;

    // Uniformy materiału
    shader.SetVec3("myMaterial.Ambient", ObjectMaterial.Ambient);
    shader.SetVec3("myMaterial.Diffuse", ObjectMaterial.Diffuse);
    shader.SetVec3("myMaterial.Specular", ObjectMaterial.Specular);
    shader.SetFloat("myMaterial.Shininess", ObjectMaterial.Shininess);
    
    // Włączamy tryb instancingu w shaderze (użyje aInstanceMatrix zamiast matModel)
    shader.SetBool("isInstanced", true);

    // Tekstura
    meshTexture->Bind(textureSlot);
    shader.SetInt("myTexture", textureSlot);

    glBindVertexArray(VAO);
    // Rysowanie 'count' instancji za jednym zamachem
    glDrawArraysInstanced(GL_TRIANGLES, 0, vertexCount, count);
    glBindVertexArray(0);
    
    // Reset flagi dla bezpieczeństwa (żeby inne obiekty rysowały się normalnie)
    shader.SetBool("isInstanced", false);
}