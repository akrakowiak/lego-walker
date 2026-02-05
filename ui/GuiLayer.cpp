#include "GuiLayer.hpp"
#include <string>
#include <algorithm>

GuiLayer::GuiLayer(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
}

GuiLayer::~GuiLayer() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void GuiLayer::BeginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void GuiLayer::EndFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void GuiLayer::RenderUI(std::vector<LightParam>& lights, int& activeLightCount, int& selectedLightIndex,
                        float& shineGround, float& shineCube, float& shineSuz, float& shineSphere,
                        int& specModel, int& unlitMode, bool& animLight, bool& animObjects, bool& showMarker,
                        bool& showMinimap, int& ppMode, bool& showFrame, bool& campfireMode, bool& flashlightMode, 
                        bool& enableEnvironmentMapping, int& reflectiveObjectIndex,
                        float& reflectionStrength,
                        int& currentSkyboxIndex, int skyboxCount,
                        int& activeSceneIndex,
                        bool& showCube, bool& showSuzanne, bool& showSphere,
                        int& cameraMode)
{
    ImGui::Begin("Controls");

    // --- Sekcja wyboru sceny ---
    ImGui::Text("SCENE MANAGEMENT");
    const char* sceneNames[] = { "Multi-Level (Levels)", "Flat Ground (Large)" };
    ImGui::Combo("Active Ground", &activeSceneIndex, sceneNames, 2);
    ImGui::Separator();

    // === NOWA SEKCJA: KAMERA ===
    ImGui::Text("CAMERA MODE");
    const char* camItems[] = { "Static (Orbit)", "TPS (Third Person)", "FPS (First Person)" };
    ImGui::Combo("Camera Type", &cameraMode, camItems, 3);
    ImGui::Separator();

    // === SEKCJA: WIDOCZNOŚĆ OBIEKTÓW ===
    ImGui::Text("OBJECT VISIBILITY");
    ImGui::Checkbox("Show Cube", &showCube);
    ImGui::Checkbox("Show Suzanne", &showSuzanne);
    ImGui::Checkbox("Show Sphere", &showSphere);
    ImGui::Separator();

    ImGui::Text("Specular model:");
    ImGui::RadioButton("Phong", &specModel, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Blinn-Phong", &specModel, 1);

    ImGui::Checkbox("Unlit Mode", (bool*)&unlitMode);
    if(unlitMode) unlitMode = 1; else unlitMode = 0;

    ImGui::Separator();

    ImGui::Text("Campfire");
    if (ImGui::Checkbox("Enable Campfire Mode", &campfireMode)) {
        if (campfireMode) flashlightMode = false;
    }

    ImGui::Separator();
    ImGui::Text("Flashlight");
    if (ImGui::Checkbox("Enable Flashlight", &flashlightMode)) {
        if (flashlightMode) campfireMode = false;
    }

    ImGui::Separator();

    ImGui::Text("Animations");
    if (!campfireMode && !flashlightMode) {
        ImGui::Checkbox("Animate Main Light", &animLight);
    } else {
        ImGui::TextDisabled("Animate Light (Disabled by mode)");
        animLight = false; 
    }

    ImGui::Checkbox("Animate Objects", &animObjects); 
    ImGui::Checkbox("Show Light Markers", &showMarker);

    ImGui::Separator();

    ImGui::Text("UI Elements");
    ImGui::Checkbox("Show Minimap", &showMinimap);

    ImGui::Separator();

    ImGui::Text("MULTI-LIGHT SYSTEM");
    ImGui::SliderInt("Active Lights Count", &activeLightCount, 0, (int)lights.size());

    std::string previewName = "Light " + std::to_string(selectedLightIndex);
    if (selectedLightIndex < lights.size()) {
        if (lights[selectedLightIndex].isDirectional) previewName += " (Dir)";
        else previewName += " (Point)";
    }

    if (ImGui::BeginCombo("Select Light to Edit", previewName.c_str())) {
        for (int i = 0; i < lights.size(); i++) {
            std::string label = "Light " + std::to_string(i);
            if(lights[i].isDirectional) label += " (Dir)"; else label += " (Point)";
            
            bool is_selected = (selectedLightIndex == i);
            if (ImGui::Selectable(label.c_str(), is_selected)) {
                selectedLightIndex = i;
            }
            if (is_selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::Separator();

    if (selectedLightIndex < lights.size()) {
        LightParam& currentLight = lights[selectedLightIndex];
        
        ImGui::Text("Editing Light Index: %d", selectedLightIndex);

        bool lockLightType = (selectedLightIndex == 0) && (campfireMode || flashlightMode);

        if (!lockLightType) {
            ImGui::RadioButton("Point", &currentLight.isDirectional, 0);
            ImGui::SameLine();
            ImGui::RadioButton("Directional", &currentLight.isDirectional, 1);
        } else {
            ImGui::TextDisabled("Light Type Locked (Active Task)");
            ImGui::Text("Current Type: %s", currentLight.isDirectional ? "Directional" : "Point");
        }

        ImGui::DragFloat3("Position", &currentLight.Position[0], 0.1f);
        
        if (currentLight.isDirectional) {
            ImGui::DragFloat3("Direction", &currentLight.Direction[0], 0.1f);
        }
        
        ImGui::ColorEdit3("Ambient", &currentLight.Ambient[0]);
        ImGui::ColorEdit3("Diffuse", &currentLight.Diffuse[0]);
        ImGui::ColorEdit3("Specular", &currentLight.Specular[0]);
        
        if (!currentLight.isDirectional || (selectedLightIndex == 0 && flashlightMode)) {
            ImGui::Text("Attenuation Factors (Const/Lin/Quad)");
            ImGui::SliderFloat3("##Att", &currentLight.Attenuation[0], 0.001f, 1.0f);
        }
    }

    ImGui::Separator();

    ImGui::Text("Post-Processing");
    const char* ppItems[] = { "None", "Inversion", "Sharpen (Convolution)" };
    ImGui::Combo("Filter Effect", &ppMode, ppItems, IM_ARRAYSIZE(ppItems));
    ImGui::Checkbox("Show Frame Overlay", &showFrame);

    ImGui::Separator();

    ImGui::Text("ENVIRONMENT");
    
    ImGui::Text("Skybox Selection:");
    const char* skyboxNames[] = { "Daylight", "Night / Custom" };
    int displayCount = std::min(skyboxCount, (int)IM_ARRAYSIZE(skyboxNames));
    
    if (ImGui::Combo("Skybox", &currentSkyboxIndex, skyboxNames, displayCount)) {
    }

    ImGui::Spacing();

    ImGui::Checkbox("Enable Env Mapping", &enableEnvironmentMapping);

    const char* objectNames[] = { "Ground", "Suzanne", "Cube", "Sphere" };
    ImGui::Combo("Reflective Object", &reflectiveObjectIndex, objectNames, 4);

    ImGui::SliderFloat("Reflection Str", &reflectionStrength, 0.0f, 1.0f);

    ImGui::Separator();

    ImGui::Text("Materials (Shininess)");
    ImGui::SliderFloat("Ground", &shineGround, 1.0f, 256.0f);
    ImGui::SliderFloat("Cube", &shineCube, 1.0f, 256.0f);
    ImGui::SliderFloat("Suzanne", &shineSuz, 1.0f, 256.0f);
    ImGui::SliderFloat("Sphere", &shineSphere, 1.0f, 256.0f);

    ImGui::End();
}