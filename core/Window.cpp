#include "Window.hpp"
#include "Application.hpp"
#include <iostream>

Window::Window(int width, int height, const std::string& title)
    : Width(width), Height(height)
{
    if (!glfwInit()) exit(EXIT_FAILURE);

    // Wersja 4.5 Core
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    Handle = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
    if (!Handle) {
        glfwTerminate();
        exit(EXIT_FAILURE);
    }
    glfwMakeContextCurrent(Handle);
    glfwSwapInterval(1); // V-Sync

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        exit(-1);
    }

    // Wa¿ne: pobranie rzeczywistego rozmiaru bufora (dla ekranów Retina/HighDPI)
    glfwGetFramebufferSize(Handle, &Width, &Height);
    glViewport(0, 0, Width, Height);

    glfwSetFramebufferSizeCallback(Handle, FramebufferSizeCallback);
}

Window::~Window() {
    glfwDestroyWindow(Handle);
    glfwTerminate();
}

void Window::SetEventUserPointer(Application* app) {
    glfwSetWindowUserPointer(Handle, app);
    glfwSetCursorPosCallback(Handle, MouseCallback);
    glfwSetScrollCallback(Handle, ScrollCallback);
    glfwSetKeyCallback(Handle, KeyCallback);
    glfwSetMouseButtonCallback(Handle, MouseButtonCallback);
}

bool Window::ShouldClose() { return glfwWindowShouldClose(Handle); }
void Window::SwapBuffers() { glfwSwapBuffers(Handle); }
void Window::PollEvents() { glfwPollEvents(); }

// --- POPRAWKA: Przekazywanie zmiany rozmiaru do Aplikacji ---
void Window::FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) {
        app->OnResize(width, height); // Wywo³ujemy now¹ metodê
    }
}

void Window::MouseCallback(GLFWwindow* window, double xpos, double ypos) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) app->OnMouseMove(xpos, ypos);
}

void Window::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) app->OnScroll(yoffset);
}
void Window::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) app->OnKey(key, action);
}
void Window::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    if (app) app->OnMouseButton(button, action);
}
