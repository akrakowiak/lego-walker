#pragma once
#include <vector>
#include <memory>
#include "Window.hpp"
#include "Camera.hpp"
#include "CSkyBox.hpp" 
#include "../graphics/Shader.hpp"
#include "../graphics/Mesh.hpp"
#include "../ui/GuiLayer.hpp"
#include "../utils/Utilities.hpp"

// --- Includy do systemu poruszania się ---
#include "CGround.hpp"
#include "CPlayer.hpp"
#include "TextRenderer.hpp"

// --- Struktura obiektów kolizyjnych (statycznych) ---
struct CollisionObject {
    glm::vec3 position;
    float radius;
};

// --- Struktura obiektów gry (interaktywnych/znajdźek) ---
struct GameObject {
    glm::vec3 position;
    float radius;
    bool isActive;
};

class Application {
public:
    Application();
    ~Application();
    void Run();

    void OnResize(int width, int height);
    void OnMouseMove(double xpos, double ypos);
    void OnScroll(double yoffset);
    void OnKey(int key, int action);
    void OnMouseButton(int button, int action);

    bool CheckCollision(const glm::vec3& position, float radius);
    void SwitchScene(int sceneIndex);

private:
    Window* window;
    Camera* camera;
    
    Shader* mainShader;
    Shader* shadowShader;
    Shader* pointShadowShader;
    Shader* postShader;
    
    GuiLayer* gui;
    Texture* frameTexture;

    std::vector<CSkyBox*> skyboxes;
    int currentSkyboxIndex;

    // --- Tryb kamery ---
    // 0 = Static, 1 = TPS (Domyślna), 2 = FPS
    int cameraMode = 1; // <--- ZMIANA: Domyślnie 1 (TPS)

    std::vector<Mesh*> meshes;
    
    std::vector<Mesh*> availableGrounds;
    int activeSceneIndex;

    CGround* terrainLogic;
    CPlayer* player;
    Mesh* playerMesh;
    
    Mesh* treeMesh;
    std::vector<glm::mat4> trees;
    std::vector<CollisionObject> treeCollisions;
    
    Mesh* flowerMesh;
    std::vector<glm::mat4> flowers;

    Mesh* rockMesh;
    std::vector<glm::mat4> rocks;
    std::vector<CollisionObject> rockCollisions;

    Mesh* coinMesh;
    std::vector<GameObject> collectibles;
    std::vector<glm::mat4> collectibleMatrices;

    Mesh* waterMesh;
    float waterLevel = -3.5f; // Stały poziom wody pod terenem

    TextRenderer* textRenderer;
    int score;

    // --- LOGIKA GRY ---
    float gameTimer;       // Czas gry w sekundach
    int totalCoinsToWin;   // Ile monet trzeba zebrać
    bool isGameOver;       // Czy przegrałeś (czas minął)
    bool isGameWon;        // Czy wygrałeś (zebrano wszystko)
    float victoryTimer;    // Czas od momentu wygranej do zamknięcia okna

    int currentFPS;
    int frameCounter;
    float timeAccumulator;

    std::vector<LightParam> sceneLights;
    int activeLightCount;
    int selectedLightIndex;

    float deltaTime;
    float lastFrame;
    float animTime;
    float lightAnimTime;

    bool isMousePressed;
    double lastMouseX, lastMouseY;

    int specModel;
    int unlitMode;
    bool animateLight;
    bool animationEnabled;
    bool showLightMarker;
    bool showMinimap;

    bool isCampfireMode;
    bool isFlashlightMode;

    float lightOrbitRadius;
    float lightOrbitSpeed;

    // === FLAGI WIDOCZNOŚCI ===
    bool showCube;
    bool showSuzanne;
    bool showSphere;

    unsigned int depthMapFBO;
    unsigned int depthMap;
    unsigned int shadowWidth, shadowHeight;
    glm::mat4 lightSpaceMatrix;

    unsigned int pointShadowFBO;
    static const int MAX_POINT_SHADOWS = 5;
    unsigned int pointDepthCubeMaps[MAX_POINT_SHADOWS];
    float shadowFarPlane;

    void InitShadowMap();
    void InitPointShadowMap();
    void Render_to_ShadowMap();
    void Render_to_PointShadowMap();

    unsigned int FBO;
    unsigned int texColorBuffer;
    unsigned int RBO;
    unsigned int quadVAO, quadVBO;
    int currentPostProcessMode = 0;
    bool showFrameOverlay = false;

    void InitPostProcessing();

    unsigned int minimapFBO;
    unsigned int minimapTexture;
    unsigned int minimapRBO;

    void InitMinimap();
    void Render_to_Minimap();
    void RenderMinimapOverlay();

    unsigned int envMapFBO[6];
    unsigned int envMapColorTexture;
    unsigned int envMapDepthTexture;
    Shader* envMapShader;
    bool enableEnvironmentMapping;
    int reflectiveObjectIndex;
    float reflectionStrength;

    void InitEnvironmentMap();
    void Render_to_EnvironmentMap();

    void InitScene();
    void UpdateLogic();
    void Render();
    
    void Render_on_Screen();
    
    void RenderScene(Shader& shader, const glm::mat4& viewMatrix, const glm::mat4& projMatrix);

    void RegenerateVegetation(int sceneIndex);

    void InitGameObjects();
};

inline void CPlayer::Move(float speed) {
    glm::vec3 newPos = Position + Direction * speed;

    if (app && app->CheckCollision(newPos, CollisionRadius)) {
        return;
    }

    if (ground) {
        float height = ground->getAltitute(glm::vec2(newPos.x, newPos.z), Position.y);
        
        if (height > -10000.0f) {
            Position = newPos;
            Position.y = height; 
        }
    } else {
        Position = newPos;
    }
}