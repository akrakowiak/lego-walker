#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../graphics/Shader.hpp"
#include "../stb_image.h" 

class CSkyBox
{
private:
    GLuint m_VAO;
    GLuint m_VBO;
    GLuint m_TextureID;
    Shader* m_Shader;

    void initMesh();
    void loadCubemap(const std::vector<std::string>& faces);

public:
    // Konstruktor przyjmuje listę 6 plików tekstur
    CSkyBox(const std::vector<std::string>& faces);
    
    // Destruktor czyści pamięć (shadery, bufory, tekstury)
    ~CSkyBox();

    // Metoda rysująca
    void Draw(const glm::mat4& matView, const glm::mat4& matProj);
};