// core/Camera.cpp
#include "Camera.hpp"

Camera::Camera() : Position(0.0f, 0.0f, 0.0f) {}

glm::mat4 Camera::GetViewMatrix() {
    glm::mat4 matView = glm::mat4(1.0f);
    matView = glm::translate(matView, glm::vec3(0.0f, -1.0f, TranslateZ)); // Base offset
    matView = glm::rotate(matView, RotateX, glm::vec3(1.0f, 0.0f, 0.0f));
    matView = glm::rotate(matView, RotateY, glm::vec3(0.0f, 1.0f, 0.0f));
    return matView;
}

void Camera::ProcessMouse(float xoffset, float yoffset) {
    RotateX += yoffset;
    RotateY += xoffset;
}

void Camera::ProcessScroll(float yoffset) {
    TranslateZ += yoffset;
}

glm::vec3 Camera::GetPositionFromView(const glm::mat4 & a_modelView) {
    // Logic from your utilities.hpp
    glm::mat4 modelViewT = transpose(a_modelView);
    glm::vec3 n1(modelViewT[0]);
    glm::vec3 n2(modelViewT[1]);
    glm::vec3 n3(modelViewT[2]);
    float d1(modelViewT[0].w);
    float d2(modelViewT[1].w);
    float d3(modelViewT[2].w);
    glm::vec3 n2n3 = cross(n2, n3);
    glm::vec3 n3n1 = cross(n3, n1);
    glm::vec3 n1n2 = cross(n1, n2);
    glm::vec3 top = (n2n3 * d1) + (n3n1 * d2) + (n1n2 * d3);
    float denom = dot(n1, n2n3);
    return top / -denom;
}