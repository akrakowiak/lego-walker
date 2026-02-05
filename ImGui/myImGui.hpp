// ---------------------------------------------------
// Obsluga ImGui
// ---------------------------------------------------
#ifndef __MY_IMGUI_HPP
#define __MY_IMGUI_HPP

#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_glfw.h"
#include "ImGui/imgui_impl_opengl3.h"

// -----------------------------------
// ImGui ImGui ImGui ImGui ImGui ImGui
// -----------------------------------
bool show_demo_window = false;
bool show_another_window = false;
bool show_animation = true;
bool animate_light = true;
bool show_light_marker = true; // renderuj sferę źródła światła dla punktowegos

ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

int spec_model = 0; // 0 = Phong, 1 = Blinn-Phong

int unlit_mode = 0; // 0 = lighting on, 1 = unlit

int light_type = 0; // 0 = punktowe, 1 = kierunkowe

// Kierunek i pozycja z UI (wartosci startowe spójne z main.cpp)
float ui_light_dir[3] = {-1.0f, -1.0f, -1.0f};
float ui_light_pos[3] = { 2.0f,  3.0f,  1.0f};

// Attenuation: konst, lin, kwad
float ui_att[3] = {1.0f, 0.0f, 0.01f};

// Intensywnosci kolorow swiatla (skladowe)
float ui_ambient[3] = {0.1f, 0.1f, 0.1f};
float ui_diffuse[3] = {1.0f, 1.0f, 1.0f};
float ui_specular[3] = {1.0f, 1.0f, 1.0f};

// Sterowanie animacja światła punktowego
float ui_light_orbit_radius = 5.0f;
float ui_light_orbit_speed  = 0.5f; // rad/s

// Materiały: regulacja połysku (shininess)
float ui_shininess_ground  = 8.0f;
float ui_shininess_cube    = 32.0f;
float ui_shininess_suzanne = 64.0f;
float ui_shininess_sphere  = 128.0f;



// Naglowki funkcji
void ImGui_Init(GLFWwindow* window);
void ImGui_Display();
void ImGui_Clean();


// -----------------------------------
// ImGui ImGui ImGui ImGui ImGui ImGui
// -----------------------------------
void ImGui_Init(GLFWwindow* window)
{
    const char* glsl_version = "#version 130";
    float main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;         // Enable Docking
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;       // Enable Multi-Viewport / Platform Windows
    //io.ConfigViewportsNoAutoMerge = true;
    //io.ConfigViewportsNoTaskBarIcon = true;
    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    //ImGui::StyleColorsLight();
    // Setup scaling
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = main_scale;        // Set initial font scale. (using io.ConfigDpiScaleFonts=true makes this unnecessary. We leave both here for documentation purpose)
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
    io.ConfigDpiScaleFonts = true;          // [Experimental] Automatically overwrite style.FontScaleDpi in Begin() when Monitor DPI changes. This will scale fonts but _NOT_ scale sizes/padding for now.
    io.ConfigDpiScaleViewports = true;      // [Experimental] Scale Dear ImGui and Platform Windows when Monitor DPI changes.
#endif

    // When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
#ifdef __EMSCRIPTEN__
    ImGui_ImplGlfw_InstallEmscriptenCallbacks(window, "#canvas");
#endif
    ImGui_ImplOpenGL3_Init(glsl_version);
}



// -----------------------------------
// ImGui ImGui ImGui ImGui ImGui ImGui
// -----------------------------------
void ImGui_Display()
{
    // Start the Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGuiIO& io = ImGui::GetIO();

    // 1. Show demo
    if (show_demo_window)
        ImGui::ShowDemoWindow(&show_demo_window);


    // 2. Show a simple window that we create ourselves. We use a Begin/End pair to create a named window.
    {
        static float f = 0.0f;
        static int counter = 0;

        ImGui::Begin("Hello, world!");                          // Create a window called "Hello, world!" and append into it.

        ImGui::Text("Specular model:");
        ImGui::RadioButton("Phong", &spec_model, 0);    // Oswietlenie Phong
        ImGui::RadioButton("Blinn-Phong", &spec_model, 1);  // Oswietlenie Blinn-Phong

        ImGui::Checkbox("Lighting enabled", (bool*)&unlit_mode); // Unlit - wlacz i wylacz oswietlenie
        if (unlit_mode) unlit_mode = 1; else unlit_mode = 0;

        ImGui::Checkbox("Animation", &show_animation); // animacja obrotowa kuli
        ImGui::Checkbox("Animate light", &animate_light);

        ImGui::Text("Light type:");
        ImGui::RadioButton("Point light", &light_type, 0);
        ImGui::RadioButton("Directional light", &light_type, 1);
        ImGui::Checkbox("Show light marker (point)", &show_light_marker);

        // Parametry światła
ImGui::Separator();
ImGui::Text("Light parameters");

// Pozycja i kierunek (UI -> uniformy)
ImGui::DragFloat3("Position (point)", ui_light_pos, 0.05f);
ImGui::DragFloat3("Direction (dir)", ui_light_dir, 0.05f);

// Kolory składowych (ambient/diffuse/specular)
ImGui::ColorEdit3("Ambient", ui_ambient);
ImGui::ColorEdit3("Diffuse", ui_diffuse);
ImGui::ColorEdit3("Specular", ui_specular);

// Attenuation (tylko dla punktowego)
ImGui::SliderFloat3("Attenuation Kc, Kl, Kq", ui_att, 0.0f, 2.0f);

// Materiały (shininess)
ImGui::Separator();
ImGui::Text("Materials (shininess)");
ImGui::SliderFloat("Ground",  &ui_shininess_ground,  1.0f, 256.0f);
ImGui::SliderFloat("Cube",    &ui_shininess_cube,    1.0f, 256.0f);
ImGui::SliderFloat("Suzanne", &ui_shininess_suzanne, 1.0f, 256.0f);
ImGui::SliderFloat("Sphere",  &ui_shininess_sphere,  1.0f, 256.0f);



        ImGui::Text("Time: %.1f ", Time);
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
        ImGui::End();
    }

    // 3. Show another simple window.
    if (show_another_window)
    {
        ImGui::Begin("Another Window", &show_another_window);   // Pass a pointer to our bool variable (the window will have a closing button that will clear the bool when clicked)
        ImGui::Text("Hello from another window!");
        if (ImGui::Button("Close Me"))
            show_another_window = false;
        ImGui::End();
    }

    // Zamykanie procesu renderowania ImGui
    ImGui::Render();


    // Renderowanie do framebuffera
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    // Update and Render additional Platform Windows
    // (Platform functions may change the current OpenGL context, so we save/restore it to make it easier to paste this code elsewhere.
    //  For this specific demo app we could also call glfwMakeContextCurrent(window) directly)
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        GLFWwindow* backup_current_context = glfwGetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(backup_current_context);
    }
}

// -----------------------------------
// ImGui ImGui ImGui ImGui ImGui ImGui
// -----------------------------------
void ImGui_Clean()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}



#endif
