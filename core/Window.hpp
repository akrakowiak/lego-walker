// core/Window.hpp
#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>

class Application; // Forward declaration

class Window {
public:
    GLFWwindow* Handle;
    int Width, Height;

    Window(int width, int height, const std::string& title);
    ~Window();

    bool ShouldClose();
    void SwapBuffers();
    void PollEvents();

    // Set user pointer to Application for callbacks
    void SetEventUserPointer(Application* app);

private:
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void MouseCallback(GLFWwindow* window, double xpos, double ypos);
    static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
};
