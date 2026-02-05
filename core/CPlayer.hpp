#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
#include <iostream>

#include "../graphics/Mesh.hpp"
#include "CGround.hpp"

// Forward declaration dla klasy Application (rozwiązuje problem pętli includów)
class Application;

class CPlayer {
public:
    glm::vec3 Position;     // Aktualna pozycja gracza
    glm::vec3 Direction;    // Wektor kierunku (gdzie patrzy)
    float RotationAngle;    // Kąt obrotu wokół osi Y (w stopniach)
    float CollisionRadius;  // Promień kolizji gracza

    Mesh* mesh;             // Wskaźnik na model graficzny (LEGO)
    CGround* ground;        // Wskaźnik na logikę terenu
    Application* app;       // Wskaźnik na aplikację (do sprawdzania kolizji)

    // Konstruktor
    CPlayer(Mesh* _mesh) : mesh(_mesh), ground(nullptr), app(nullptr) {
        // Pozycja startowa (zostanie nadpisana przez logikę terenu w InitScene)
        Position = glm::vec3(0.0f, 10.0f, 0.0f); 
        Direction = glm::vec3(1.0f, 0.0f, 0.0f); // Domyślnie patrzy w oś X
        RotationAngle = 0.0f;
        CollisionRadius = 0.5f; // Promień kolizji gracza
    }

    void SetGround(CGround* _ground) {
        ground = _ground;
    }

    void SetApplication(Application* _app) {
        app = _app;
    }

    void Rotate(float angle) {
        RotationAngle += angle;
        // Aktualizacja wektora kierunku na podstawie kąta
        Direction.x = cos(glm::radians(RotationAngle));
        Direction.z = -sin(glm::radians(RotationAngle));
        Direction.y = 0.0f;
        Direction = glm::normalize(Direction);
    }

    // Deklaracja metody Move - implementacja wymaga definicji Application!
    // (Patrz kod poniżej do wklejenia do .cpp)
    void Move(float speed);

    void Update(GLFWwindow* window, float deltaTime) {
        float rotSpeed = 120.0f * deltaTime;
        float moveSpeed = 8.0f * deltaTime;

        // Sterowanie
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) Rotate(rotSpeed);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) Rotate(-rotSpeed);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) Move(moveSpeed);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) Move(-moveSpeed);

        UpdateMatrix();
    }

    void Draw(Shader& shader) {
        if (mesh) {
            mesh->Draw(shader);
        }
    }

private:
    void UpdateMatrix() {
        if (!mesh) return;

        glm::mat4 model = glm::mat4(1.0f);
        
        // 1. Translacja
        model = glm::translate(model, Position);
        
        // 2. Obrót
        model = glm::rotate(model, glm::radians(RotationAngle), glm::vec3(0.0f, 1.0f, 0.0f));
        
        // 3. Skalowanie
        model = glm::scale(model, glm::vec3(1.5f)); 

        mesh->ModelMatrix = model;
    }
};