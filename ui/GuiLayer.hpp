#pragma once

#include "../utils/Utilities.hpp" 
#include <vector>                 

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

class GuiLayer {
public:
    GuiLayer(GLFWwindow* window);
    ~GuiLayer();
    void BeginFrame();
    void EndFrame();

void RenderUI(std::vector<LightParam>& lights, int& activeLightCount, int& selectedLightIndex,
              float& shineGround, float& shineCube, float& shineSuz, float& shineSphere, 
              int& specModel, int& unlitMode, bool& animLight, bool& animObjects, 
              bool& showMarker, bool& showMinimap, int& ppMode, bool& showFrame, 
              bool& campfireMode, bool& flashlightMode, 
              bool& enableEnvironmentMapping, int& reflectiveObjectIndex,
              float& reflectionStrength,
              int& currentSkyboxIndex, int skyboxCount,
              int& activeSceneIndex,
              bool& showCube, bool& showSuzanne, bool& showSphere,
              int& cameraMode); // <--- DODANY PARAMETR NA KOŃCU
};