// core/Camera.hpp
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    glm::vec3 Position;
    float RotateX = 0.0f;
    float RotateY = 0.0f;
    float TranslateZ = -12.0f;

    Camera();
    glm::mat4 GetViewMatrix();
    glm::vec3 GetPositionFromView(const glm::mat4& view); // Logic extracted from utilities.hpp

    void ProcessMouse(float xoffset, float yoffset);
    void ProcessScroll(float yoffset);
};