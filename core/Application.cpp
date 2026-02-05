#include "Application.hpp"
#include <iostream>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <string>

Application::Application() {
    window = new Window(1280, 720, "LEGO Walker");
    window->SetEventUserPointer(this);
    camera = new Camera();

    // Inicjalizacja wskaźników
    terrainLogic = nullptr;
    player = nullptr;
    playerMesh = nullptr;
    treeMesh = nullptr;
    flowerMesh = nullptr;
    rockMesh = nullptr;
    coinMesh = nullptr;
    textRenderer = nullptr;

    isMousePressed = false;
    lastMouseX = 0;
    lastMouseY = 0;
    lastFrame = 0.0f;
    score = 0;

    currentFPS = 0;
    frameCounter = 0;
    timeAccumulator = 0.0f;

    animationEnabled = true;
    animTime = 0.0f;
    lightAnimTime = 0.0f; 

    animateLight = true;
    showLightMarker = false;
    specModel = 0; 
    unlitMode = 0;
    lightOrbitRadius = 5.0f;
    lightOrbitSpeed = 0.5f;

    isCampfireMode = false;   
    isFlashlightMode = false; 

    showCube = false;
    showSuzanne = false;
    showSphere = false;
    
    activeLightCount = 1;
    selectedLightIndex = 0;
    activeSceneIndex = 0;

    mainShader = new Shader("shaders/vertex.glsl", "shaders/fragment.glsl");
    shadowShader = new Shader("shaders/shadow_vertex.glsl", "shaders/shadow_fragment.glsl");
    postShader = new Shader("shaders/post_vertex.glsl", "shaders/post_fragment.glsl");
    pointShadowShader = new Shader("shaders/point_shadow_vertex.glsl", "shaders/point_shadow_fragment.glsl");

    frameTexture = new Texture("assets/frame.png");
    textRenderer = new TextRenderer(window->Width, window->Height);

    InitScene();
    
    Material matTree = { {0.2f,0.2f,0.2f}, {0.5f,0.7f,0.3f}, {0.1f,0.1f,0.1f}, 16.0f };
    treeMesh = new Mesh("assets/tree.obj", "assets/grass.jpg", matTree);

    flowerMesh = new Mesh("assets/flower.obj", "assets/flower.png", 
                      { {0.1f,0.1f,0.1f}, {0.8f,0.8f,0.8f}, {0.0f,0.0f,0.0f}, 32.0f });

    Material matRock = { {0.1f,0.1f,0.1f}, {0.6f,0.6f,0.6f}, {0.1f,0.1f,0.1f}, 32.0f };
    rockMesh = new Mesh("assets/rock.obj", "assets/blue-stone-texture.jpg", matRock);

    Material matCoin = { {0.2f,0.2f,0.0f}, {1.0f,0.8f,0.0f}, {1.0f,1.0f,1.0f}, 64.0f };
    coinMesh = new Mesh("assets/sphere.obj", "assets/yellow-wall.jpg", matCoin); 

    RegenerateVegetation(activeSceneIndex);

    InitShadowMap();      
    InitPointShadowMap(); 
    InitPostProcessing();

    gui = new GuiLayer(window->Handle);
    showMinimap = true;

    shadowFarPlane = 25.0f;

    std::vector<std::string> facesDay = {
        "assets/skybox/Daylight Box_Right.bmp",
        "assets/skybox/Daylight Box_Left.bmp",
        "assets/skybox/Daylight Box_Top.bmp",
        "assets/skybox/Daylight Box_Bottom.bmp",
        "assets/skybox/Daylight Box_Front.bmp", 
        "assets/skybox/Daylight Box_Back.bmp"
    };

    std::vector<std::string> facesNight = {
        "assets/skybox/1.png", "assets/skybox/2.png", "assets/skybox/3.png",
        "assets/skybox/4.png", "assets/skybox/5.png", "assets/skybox/6.png"
    };

    skyboxes.push_back(new CSkyBox(facesDay));   
    skyboxes.push_back(new CSkyBox(facesNight)); 
    currentSkyboxIndex = 0;
}

Application::~Application() {
    delete gui;
    delete mainShader;
    delete shadowShader;
    delete pointShadowShader;
    delete postShader;
    delete frameTexture;
    delete camera;
    
    if(textRenderer) delete textRenderer;

    delete terrainLogic;
    delete player;
    delete playerMesh;

    for (auto sb : skyboxes) delete sb;
    skyboxes.clear();

    if (waterMesh) delete waterMesh;

    delete treeMesh;   
    delete flowerMesh; 
    delete rockMesh;
    delete coinMesh;
    
    for (auto g : availableGrounds) delete g;
    availableGrounds.clear();

    for(size_t i = 1; i < meshes.size(); i++) {
        delete meshes[i];
    }
    meshes.clear();

    // Czyszczenie OpenGL
    glDeleteFramebuffers(1, &depthMapFBO);
    glDeleteTextures(1, &depthMap);
    glDeleteFramebuffers(1, &pointShadowFBO);
    glDeleteTextures(MAX_POINT_SHADOWS, pointDepthCubeMaps);
    glDeleteFramebuffers(1, &FBO);
    glDeleteTextures(1, &texColorBuffer);
    glDeleteRenderbuffers(1, &RBO);
    glDeleteVertexArrays(1, &quadVAO);
    glDeleteBuffers(1, &quadVBO);
    glDeleteFramebuffers(1, &minimapFBO);
    glDeleteTextures(1, &minimapTexture);
    glDeleteRenderbuffers(1, &minimapRBO);

    for(int i = 0; i < 6; i++) glDeleteFramebuffers(1, &envMapFBO[i]);
    glDeleteTextures(1, &envMapColorTexture);
    glDeleteTextures(1, &envMapDepthTexture);
    delete envMapShader;

    delete window;
}

void Application::RegenerateVegetation(int sceneIndex) {
    trees.clear();
    treeCollisions.clear();
    flowers.clear();

    int treeCount = 0;
    float treeRange = 0.0f;
    int flowerCount = 0;
    float flowerRange = 0.0f;
    float yOffsetCheck = 20.0f; 

    if (sceneIndex == 0) { 
        treeCount = 20;
        treeRange = 18.0f;
        flowerCount = 500;
        flowerRange = 20.0f;
        yOffsetCheck = 30.0f; 
    } 
    else if (sceneIndex == 1) {
        treeCount = 150;
        treeRange = 70.0f;
        flowerCount = 8000;
        flowerRange = 80.0f;
        yOffsetCheck = 20.0f;
    }

    for(int i = 0; i < treeCount; i++) {
        float randomX = (float(rand() % 1000) / 1000.0f) * (2.0f * treeRange) - treeRange;
        float randomZ = (float(rand() % 1000) / 1000.0f) * (2.0f * treeRange) - treeRange;
        
        float h = -99999.0f;
        if (terrainLogic) {
            h = terrainLogic->getAltitute(glm::vec2(randomX, randomZ), yOffsetCheck);
        }
        
        if (h < -1000.0f) continue;

        float scale = ((rand() % 80) / 100.0f) + 0.8f;
        float rotation = (rand() % 360);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(randomX, h, randomZ));
        model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(scale));
        
        trees.push_back(model);
        
        CollisionObject collision;
        collision.position = glm::vec3(randomX, h, randomZ);
        collision.radius = scale * 0.5f; 
        treeCollisions.push_back(collision);
    }

    for(int i = 0; i < flowerCount; i++) {
        float randomX = (float(rand() % 1000) / 1000.0f) * (2.0f * flowerRange) - flowerRange;
        float randomZ = (float(rand() % 1000) / 1000.0f) * (2.0f * flowerRange) - flowerRange;

        float h = -99999.0f;
        if (terrainLogic) {
            h = terrainLogic->getAltitute(glm::vec2(randomX, randomZ), yOffsetCheck);
        }

        if (h < -1000.0f) continue;

        float scale = ((rand() % 60) / 100.0f) + 0.7f;
        float rotation = (rand() % 360);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(randomX, h, randomZ));
        model = glm::rotate(model, glm::radians(rotation), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(scale));
        
        flowers.push_back(model);
    }

    if (treeMesh) treeMesh->SetupInstancing(trees);
    if (flowerMesh) flowerMesh->SetupInstancing(flowers);
    
    InitGameObjects();
    std::cout << "Zregenerowano scene.\n";
}

void Application::InitGameObjects() {
    rocks.clear();
    rockCollisions.clear();
    collectibles.clear();
    collectibleMatrices.clear();
    
    gameTimer = 180.0f; 
    isGameOver = false;
    isGameWon = false;
    victoryTimer = 0.0f;
    score = 0;

    float range = (activeSceneIndex == 0) ? 18.0f : 70.0f;
    float yCheck = (activeSceneIndex == 0) ? 30.0f : 20.0f;

    // Kamienie
    int rockCount = (activeSceneIndex == 0) ? 10 : 40;
    for(int i = 0; i < rockCount; i++) {
        float rX = ((rand() % 100) / 50.0f - 1.0f) * range;
        float rZ = ((rand() % 100) / 50.0f - 1.0f) * range;
        
        float h = -99999.0f;
        if (terrainLogic) h = terrainLogic->getAltitute(glm::vec2(rX, rZ), yCheck);
        if (h < -1000.0f) continue;

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(rX, h, rZ));
        
        float scale = ((rand() % 50) / 100.0f) + 0.5f; 
        model = glm::scale(model, glm::vec3(scale));
        rocks.push_back(model);

        CollisionObject col;
        col.position = glm::vec3(rX, h, rZ);
        col.radius = scale * 0.8f; 
        rockCollisions.push_back(col);
    }
    if(rockMesh) rockMesh->SetupInstancing(rocks);

    // Monety
    int coinCount = (activeSceneIndex == 0) ? 15 : 50;
    for(int i = 0; i < coinCount; i++) {
        float rX = ((rand() % 100) / 50.0f - 1.0f) * range;
        float rZ = ((rand() % 100) / 50.0f - 1.0f) * range;
        
        float h = -99999.0f;
        if (terrainLogic) h = terrainLogic->getAltitute(glm::vec2(rX, rZ), yCheck);
        if (h < -1000.0f) continue;

        GameObject coin;
        coin.position = glm::vec3(rX, h + 0.8f, rZ);
        coin.radius = 0.6f; 
        coin.isActive = true;
        collectibles.push_back(coin);
    }
    
    totalCoinsToWin = collectibles.size();
    std::cout << "Rozpoczeto gre! Czas: " << gameTimer << "s, Monet do zebrania: " << totalCoinsToWin << std::endl;
}

void Application::SwitchScene(int sceneIndex) {
    if (sceneIndex < 0 || sceneIndex >= availableGrounds.size()) return;
    if (sceneIndex == activeSceneIndex && terrainLogic != nullptr) return; 

    activeSceneIndex = sceneIndex;
    
    meshes[0] = availableGrounds[activeSceneIndex];

    delete terrainLogic;
    terrainLogic = new CGround(meshes[0]);

    if (player) {
        player->SetGround(terrainLogic);
        float currentH = terrainLogic->getAltitute(glm::vec2(player->Position.x, player->Position.z), player->Position.y + 50.0f);
        
        if (currentH > -1000.0f) {
            player->Position.y = currentH;
        } else {
            player->Position = glm::vec3(0.0f, 10.0f, 0.0f);
        }
    }

    RegenerateVegetation(activeSceneIndex);
}

void Application::InitShadowMap() {
    const unsigned int SHADOW_WIDTH = 2048, SHADOW_HEIGHT = 2048;
    shadowWidth = SHADOW_WIDTH;
    shadowHeight = SHADOW_HEIGHT;

    glGenFramebuffers(1, &depthMapFBO);
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
                 SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::InitPointShadowMap() {
    const unsigned int SHADOW_WIDTH = 1024, SHADOW_HEIGHT = 1024;
    glGenFramebuffers(1, &pointShadowFBO);
    glGenTextures(MAX_POINT_SHADOWS, pointDepthCubeMaps);

    for(int i = 0; i < MAX_POINT_SHADOWS; i++) {
        glBindTexture(GL_TEXTURE_CUBE_MAP, pointDepthCubeMaps[i]);
        for (unsigned int face = 0; face < 6; ++face) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_DEPTH_COMPONENT,
                         SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, pointShadowFBO);
    glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, pointDepthCubeMaps[0], 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::InitPostProcessing() {
    float quadVertices[] = {
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    glGenTextures(1, &texColorBuffer);
    glBindTexture(GL_TEXTURE_2D, texColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, window->Width, window->Height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texColorBuffer, 0);

    glGenRenderbuffers(1, &RBO);
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, window->Width, window->Height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::InitMinimap() {
    const int MINIMAP_SIZE = 256;
    glGenFramebuffers(1, &minimapFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, minimapFBO);
    glGenTextures(1, &minimapTexture);
    glBindTexture(GL_TEXTURE_2D, minimapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, MINIMAP_SIZE, MINIMAP_SIZE, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, minimapTexture, 0);

    glGenRenderbuffers(1, &minimapRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, minimapRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, MINIMAP_SIZE, MINIMAP_SIZE);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, minimapRBO);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::OnResize(int width, int height) {
    window->Width = width;
    window->Height = height;
    glViewport(0, 0, width, height);

    if (textRenderer) {
        textRenderer->SetProjection(width, height);
    }

    glBindTexture(GL_TEXTURE_2D, texColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

    glBindRenderbuffer(GL_RENDERBUFFER, RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
}

void Application::InitScene() {
    glEnable(GL_DEPTH_TEST);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    Material matGround = { {0.2f,0.2f,0.2f}, {0.4f,0.4f,0.4f}, {0.05f,0.05f,0.05f}, 8.0f };
    Material matSuzanne = { {0.2f,0.2f,0.2f}, {0.2f,0.6f,0.8f}, {1.0f,1.0f,1.0f}, 64.0f };
    Material matCube = { {0.2f,0.2f,0.2f}, {0.6f,0.2f,0.2f}, {0.4f,0.4f,0.4f}, 32.0f };
    Material matSphere = { {0.2f,0.2f,0.2f}, {0.8f,0.8f,0.2f}, {1.0f,1.0f,1.0f}, 128.0f };
    Material matWater = { {0.1f, 0.1f, 0.2f}, {0.2f, 0.4f, 0.8f}, {1.0f, 1.0f, 1.0f}, 128.0f };
    waterMesh = new Mesh("assets/cube.obj", "assets/water.jpg", matWater);

    availableGrounds.clear();
    availableGrounds.push_back(new Mesh("assets/scene-levels.obj", "assets/grasslight-big.jpg", matGround)); 
    availableGrounds.push_back(new Mesh("assets/ground-large.obj", "assets/grasslight-big.jpg", matGround)); 
    
    activeSceneIndex = 0;

    meshes.push_back(availableGrounds[activeSceneIndex]); 
    meshes.push_back(new Mesh("assets/suzanne.obj", "assets/yellow-wall.jpg", matSuzanne));
    meshes.push_back(new Mesh("assets/cube.obj", "assets/redstone.jpg", matCube)); 
    meshes.push_back(new Mesh("assets/sphere.obj", "assets/world.jpg", matSphere)); 

    terrainLogic = new CGround(meshes[0]);
    Material matLego = { {0.2f,0.2f,0.2f}, {0.8f,0.8f,0.2f}, {0.5f,0.5f,0.5f}, 32.0f };
    playerMesh = new Mesh("assets/lego.obj", "assets/lego.png", matLego);

    player = new CPlayer(playerMesh);
    player->SetGround(terrainLogic);
    player->SetApplication(this); 

    float startH = terrainLogic->getAltitute(glm::vec2(0.0f, 0.0f), 20.0f);
    if(startH > -1000.0f) {
        player->Position = glm::vec3(0.0f, startH, 0.0f);
    } else {
        player->Position = glm::vec3(5.0f, 5.0f, 0.0f); 
    }

    sceneLights.clear();
    LightParam sun;
    sun.Ambient = glm::vec3(0.1f, 0.1f, 0.1f);
    sun.Diffuse = glm::vec3(1.0f, 1.0f, 0.9f);
    sun.Specular = glm::vec3(1.0f, 1.0f, 1.0f);
    sun.Attenuation = glm::vec3(1.0f, 0.0f, 0.01f);
    sun.Position = glm::vec3(2.0f, 15.0f, 1.0f); 
    sun.Direction = glm::vec3(-0.5f, -1.0f, -0.3f);
    sun.isDirectional = 1; 
    sceneLights.push_back(sun);

    LightParam redL;
    redL.Ambient = glm::vec3(0.0f);
    redL.Diffuse = glm::vec3(0.8f, 0.0f, 0.0f);
    redL.Specular = glm::vec3(1.0f, 0.2f, 0.2f);
    redL.Position = glm::vec3(-4.0f, 8.0f, -4.0f);
    redL.Attenuation = glm::vec3(1.0f, 0.14f, 0.07f);
    redL.isDirectional = 0; 
    redL.Direction = glm::vec3(0.0f);
    sceneLights.push_back(redL);

    LightParam blueL = redL;
    blueL.Diffuse = glm::vec3(0.0f, 0.2f, 1.0f);
    blueL.Specular = glm::vec3(0.2f, 0.2f, 1.0f);
    blueL.Position = glm::vec3(4.0f, 3.0f, 4.0f);
    sceneLights.push_back(blueL);

    LightParam greenL = redL;
    greenL.Diffuse = glm::vec3(0.0f, 1.0f, 0.0f);
    greenL.Specular = glm::vec3(0.2f, 1.0f, 0.2f);
    greenL.Position = glm::vec3(-3.0f, 5.5f, 3.0f);
    sceneLights.push_back(greenL);

    LightParam yellowL = redL;
    yellowL.Diffuse = glm::vec3(1.0f, 1.0f, 0.0f);
    yellowL.Specular = glm::vec3(1.0f, 1.0f, 0.2f);
    yellowL.Position = glm::vec3(3.0f, 6.0f, -3.0f);
    sceneLights.push_back(yellowL);

    activeLightCount = 5; 
    selectedLightIndex = 0;

    glm::mat4 waterModel = glm::mat4(1.0f);
    waterModel = glm::translate(waterModel, glm::vec3(0.0f, waterLevel, 0.0f));
    waterModel = glm::scale(waterModel, glm::vec3(200.0f, 0.1f, 200.0f)); // Bardzo szeroka i długa płaszczyzna
    waterMesh->ModelMatrix = waterModel;

    enableEnvironmentMapping = false;
    reflectiveObjectIndex = 3;
    reflectionStrength = 0.5f;
    envMapShader = new Shader("shaders/envmap_vertex.glsl", "shaders/envmap_fragment.glsl");
    InitEnvironmentMap();

    InitMinimap();
}

void Application::InitEnvironmentMap() {
    const int ENVMAP_SIZE = 512;
    glGenTextures(1, &envMapColorTexture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envMapColorTexture);
    for (int i = 0; i < 6; i++) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, ENVMAP_SIZE, ENVMAP_SIZE, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glGenTextures(1, &envMapDepthTexture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envMapDepthTexture);
    for (int i = 0; i < 6; i++) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT24, ENVMAP_SIZE, ENVMAP_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(6, envMapFBO);
    for (int i = 0; i < 6; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, envMapFBO[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, envMapColorTexture, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, envMapDepthTexture, 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::Render_to_EnvironmentMap() {
    if (!enableEnvironmentMapping) return;

    const int ENVMAP_SIZE = 512;
    glm::vec3 center = glm::vec3(meshes[reflectiveObjectIndex]->ModelMatrix[3]);
    glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);

    std::vector<glm::mat4> views = {
        glm::lookAt(center, center + glm::vec3( 1, 0, 0), glm::vec3(0,-1, 0)),
        glm::lookAt(center, center + glm::vec3(-1, 0, 0), glm::vec3(0,-1, 0)),
        glm::lookAt(center, center + glm::vec3( 0, 1, 0), glm::vec3(0, 0, 1)),
        glm::lookAt(center, center + glm::vec3( 0,-1, 0), glm::vec3(0, 0,-1)),
        glm::lookAt(center, center + glm::vec3( 0, 0, 1), glm::vec3(0,-1, 0)),
        glm::lookAt(center, center + glm::vec3( 0, 0,-1), glm::vec3(0,-1, 0))
    };

    envMapShader->Use();
    envMapShader->SetVec3("lightPos", sceneLights[0].Position);
    envMapShader->SetVec3("lightColor", sceneLights[0].Diffuse);
    envMapShader->SetFloat("time", glfwGetTime());

    for (int face = 0; face < 6; face++) {
        glBindFramebuffer(GL_FRAMEBUFFER, envMapFBO[face]);
        glViewport(0, 0, ENVMAP_SIZE, ENVMAP_SIZE);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        envMapShader->SetMat4("matProj", projection);
        envMapShader->SetMat4("matView", views[face]);
        
        if (0 != reflectiveObjectIndex) meshes[0]->Draw(*envMapShader, 0);
        if (showSuzanne && 1 != reflectiveObjectIndex) meshes[1]->Draw(*envMapShader, 0);
        if (showCube && 2 != reflectiveObjectIndex) meshes[2]->Draw(*envMapShader, 0);
        if (showSphere && 3 != reflectiveObjectIndex) meshes[3]->Draw(*envMapShader, 0);

        if(player) player->Draw(*envMapShader);
        
        glDisable(GL_CULL_FACE);
        if(treeMesh) treeMesh->DrawInstanced(*envMapShader, trees.size());
        if(flowerMesh) flowerMesh->DrawInstanced(*envMapShader, flowers.size());
        if(rockMesh) rockMesh->DrawInstanced(*envMapShader, rocks.size());
        if(coinMesh) coinMesh->DrawInstanced(*envMapShader, collectibleMatrices.size());
        glEnable(GL_CULL_FACE);
        
        if (!skyboxes.empty() && currentSkyboxIndex >= 0 && currentSkyboxIndex < skyboxes.size()) {
             skyboxes[currentSkyboxIndex]->Draw(views[face], projection);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, window->Width, window->Height);
}

void Application::Run() {
    while (!window->ShouldClose()) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        window->PollEvents();
        gui->BeginFrame();

        UpdateLogic();
        Render();

        int guiSceneIndex = activeSceneIndex;

        gui->RenderUI(sceneLights, activeLightCount, selectedLightIndex,
                      meshes[0]->ObjectMaterial.Shininess,
                      meshes[2]->ObjectMaterial.Shininess,
                      meshes[1]->ObjectMaterial.Shininess,
                      meshes[3]->ObjectMaterial.Shininess,
                      specModel, unlitMode, animateLight, animationEnabled,
                      showLightMarker, showMinimap, currentPostProcessMode, showFrameOverlay,
                      isCampfireMode, isFlashlightMode,
                      enableEnvironmentMapping, reflectiveObjectIndex, reflectionStrength,
                      currentSkyboxIndex, (int)skyboxes.size(),
                      guiSceneIndex,
                      showCube, showSuzanne, showSphere,
                      cameraMode); 

        if (guiSceneIndex != activeSceneIndex) {
            SwitchScene(guiSceneIndex);
        }
        
        gui->EndFrame();
        window->SwapBuffers();
    }
}

void Application::UpdateLogic() {
    if (animationEnabled) animTime += deltaTime;
    if (animateLight) lightAnimTime += deltaTime;

    // === OBLICZANIE FPS ===
    frameCounter++;             
    timeAccumulator += deltaTime; 
    if (timeAccumulator >= 1.0f) {
        currentFPS = frameCounter;
        frameCounter = 0;
        timeAccumulator = 0.0f;
    }

    // --- LOGIKA GRY ---
    if (isGameWon) {
        victoryTimer += deltaTime;
        if (victoryTimer > 3.0f) {
            glfwSetWindowShouldClose(window->Handle, true); 
        }
    }
    else if (isGameOver) {
        victoryTimer += deltaTime; // Używamy tego samego timera dla przegranej
        if (victoryTimer > 3.0f) {
            glfwSetWindowShouldClose(window->Handle, true); 
        }
    }
    else {
        gameTimer -= deltaTime;
        if (gameTimer <= 0.0f) {
            gameTimer = 0.0f;
            isGameOver = true;
            victoryTimer = 0.0f; // Resetujemy timer przy rozpoczęciu odliczania do zamknięcia
            std::cout << "Koniec czasu! Game Over." << std::endl;
        }

        if (score >= totalCoinsToWin && totalCoinsToWin > 0) {
            isGameWon = true;
            victoryTimer = 0.0f; // Już było, ale dla spójności
            std::cout << "Wygrana! Wszystkie monety zebrane." << std::endl;
        }

        if (player) {
            player->Update(window->Handle, deltaTime);
            
            bool collectedAny = false;
            for (auto& coin : collectibles) {
                if (!coin.isActive) continue;
                float dist = glm::distance(player->Position, coin.position);
                if (dist < 1.1f) {
                    coin.isActive = false;
                    score++;
                    collectedAny = true;
                }
            }
            
            collectibleMatrices.clear();
            float time = glfwGetTime();
            for (const auto& coin : collectibles) {
                if (coin.isActive) {
                    glm::mat4 model = glm::mat4(1.0f);
                    model = glm::translate(model, coin.position);
                    model = glm::rotate(model, time * 2.0f, glm::vec3(0.0f, 1.0f, 0.0f));
                    model = glm::scale(model, glm::vec3(0.3f));
                    collectibleMatrices.push_back(model);
                }
            }
            if (coinMesh) coinMesh->SetupInstancing(collectibleMatrices);
        }
    }

    if (isFlashlightMode) {
        sceneLights[0].isDirectional = 1;
        glm::mat4 view = camera->GetViewMatrix();

        if (player && cameraMode != 0) {
           // Opcjonalna logika kamery gracza
        }

        glm::vec3 camPos = camera->GetPositionFromView(view);
        glm::vec3 camRight = glm::vec3(view[0][0], view[1][0], view[2][0]);
        glm::vec3 camUp    = glm::vec3(view[0][1], view[1][1], view[2][1]);
        glm::vec3 camFront = -glm::vec3(view[0][2], view[1][2], view[2][2]);

        sceneLights[0].Position = camPos + (camRight * 0.5f) + (camUp * -0.2f);
        sceneLights[0].Direction = glm::normalize(camFront);
        sceneLights[0].Attenuation = glm::vec3(1.0f, 0.09f, 0.032f);

    } else if (isCampfireMode) {
        sceneLights[0].isDirectional = 0;
        sceneLights[0].Position = glm::vec3(0.0f, 0.5f, 0.0f);
        sceneLights[0].Diffuse = glm::vec3(1.0f, 0.5f, 0.05f);
        sceneLights[0].Specular = glm::vec3(1.0f, 0.8f, 0.2f);

        float time = glfwGetTime();
        float noise = (rand() % 100) / 100.0f;
        float flicker = sin(time * 12.0f) * 0.15f + cos(time * 25.0f) * 0.10f + noise * 0.10f;
        sceneLights[0].Attenuation.y = 0.14f + flicker * 0.1f;
        sceneLights[0].Attenuation.z = 0.07f + flicker * 0.05f;

    } else {
        if (animateLight) {
            float angle = lightAnimTime * lightOrbitSpeed;
            if (sceneLights[0].isDirectional == 0) {
                sceneLights[0].Position.x = lightOrbitRadius * cos(angle);
                sceneLights[0].Position.z = lightOrbitRadius * sin(angle);
                sceneLights[0].Position.y = 5.0f;
            } else {
                float dirX = sin(angle);
                float dirZ = cos(angle);
                sceneLights[0].Direction = glm::normalize(glm::vec3(dirX, -0.5f, dirZ));
            }
        }
    }

    if (animateLight && sceneLights.size() > 1) {
        float time = lightAnimTime; 
        if (sceneLights.size() > 1) { 
            sceneLights[1].Position.x = 6.0f * sin(time * 0.8f);
            sceneLights[1].Position.z = 6.0f * cos(time * 0.8f);
            sceneLights[1].Position.y = 4.0f + sin(time * 2.0f) * 0.5f; 
        }
        if (sceneLights.size() > 2) { 
            sceneLights[2].Position.x = 8.0f * cos(time * -1.2f + 2.0f); 
            sceneLights[2].Position.z = 5.0f * sin(time * -1.2f + 2.0f);
            sceneLights[2].Position.y = 5.0f + cos(time) * 1.0f;
        }
        if (sceneLights.size() > 3) { 
            sceneLights[3].Position.x = 7.0f * sin(time * 0.5f + 4.0f);
            sceneLights[3].Position.z = 7.0f * cos(time * 0.5f + 4.0f);
            sceneLights[3].Position.y = 4.5f;
        }
        if (sceneLights.size() > 4) { 
            sceneLights[4].Position.x = 5.0f * cos(time * 1.0f); 
            sceneLights[4].Position.z = 5.0f * sin(time * 1.0f);
            sceneLights[4].Position.y = 3.5f + sin(time) * 0.5f;
        }
    }

    meshes[0]->ModelMatrix = glm::mat4(1.0f); 
    meshes[2]->ModelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    meshes[2]->ModelMatrix = glm::rotate(meshes[2]->ModelMatrix, animTime, glm::vec3(0.0f, 1.0f, 0.0f));

    float currentY = 2.5f + std::abs(sin(animTime * 3.0f)) * 1.5f;
    meshes[1]->ModelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, currentY, 0.0f));
    meshes[1]->ModelMatrix = glm::rotate(meshes[1]->ModelMatrix, 0.7f * animTime, glm::vec3(0.0f, 1.0f, 0.0f));

    float orbitR = 2.0f;
    meshes[3]->ModelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(orbitR * cos(animTime), 4.5f, orbitR * sin(animTime)));
}

void Application::RenderScene(Shader& shader, const glm::mat4& viewMatrix, const glm::mat4& projMatrix) {
    shader.SetMat4("matView", viewMatrix);
    shader.SetMat4("matProj", projMatrix);

    // 1. Renderowanie terenu (z wyłączonym cullingiem, jak ustaliliśmy wcześniej)
    shader.SetInt("CurrentObject", 0);
    glDisable(GL_CULL_FACE);
    meshes[0]->Draw(shader, 0);
    glEnable(GL_CULL_FACE);

    // 2. Renderowanie wody
    shader.SetInt("CurrentObject", -1); // Możesz przypisać wodzie ID, jeśli potrzebujesz specyficznej logiki w shaderze
    waterMesh->Draw(shader, 0);

    shader.SetInt("CurrentObject", 0);

    glDisable(GL_CULL_FACE); // Wyłączamy obcinanie ścian dla ziemi
    meshes[0]->Draw(shader, 0);
    glEnable(GL_CULL_FACE);  // Przywracamy culling dla reszty obiektów

    meshes[0]->Draw(shader, 0);
    
    if (showSuzanne) {
        shader.SetInt("CurrentObject", 1);
        meshes[1]->Draw(shader, 0);
    }
    if (showCube) {
        shader.SetInt("CurrentObject", 2);
        meshes[2]->Draw(shader, 0);
    }
    if (showSphere) {
        shader.SetInt("CurrentObject", 3);
        meshes[3]->Draw(shader, 0);
    }

    shader.SetInt("CurrentObject", -1);
    if (player) {
        player->Draw(shader);
    }

    shader.SetFloat("time", glfwGetTime());
    if (player) {
        shader.SetVec3("playerPos", player->Position);
    } else {
        shader.SetVec3("playerPos", glm::vec3(0.0f));
    }
    
    glDisable(GL_CULL_FACE);
    
    shader.SetBool("enableHighlight", true);
    shader.SetFloat("collisionRadius", 0.7f);
    if (treeMesh) treeMesh->DrawInstanced(shader, trees.size());

    shader.SetBool("enableHighlight", false);
    if (flowerMesh) flowerMesh->DrawInstanced(shader, flowers.size());
    
    shader.SetBool("enableHighlight", true);
    shader.SetFloat("collisionRadius", 0.8f);
    if (rockMesh) rockMesh->DrawInstanced(shader, rocks.size());
    
    shader.SetBool("enableHighlight", false);
    if (coinMesh) coinMesh->DrawInstanced(shader, collectibleMatrices.size());

    glEnable(GL_CULL_FACE);
}

void Application::Render() {
    if (sceneLights[0].isDirectional == 1) Render_to_ShadowMap();
    Render_to_PointShadowMap();
    if (enableEnvironmentMapping) Render_to_EnvironmentMap();
    if (showMinimap) Render_to_Minimap();
    Render_on_Screen();
}

void Application::Render_to_ShadowMap() {
    glm::mat4 lightProjection, lightView;
    if (isFlashlightMode) {
        lightProjection = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 50.0f);
        lightView = glm::lookAt(sceneLights[0].Position, sceneLights[0].Position + sceneLights[0].Direction, glm::vec3(0.0f, 1.0f, 0.0f));
    } else {
        lightProjection = glm::ortho(-25.0f, 25.0f, -25.0f, 25.0f, 1.0f, 50.0f); 
        glm::vec3 lightPos = -glm::normalize(sceneLights[0].Direction) * 25.0f;
        lightView = glm::lookAt(lightPos, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    lightSpaceMatrix = lightProjection * lightView;
    glViewport(0, 0, shadowWidth, shadowHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    shadowShader->Use();
    shadowShader->SetMat4("lightSpaceMatrix", lightSpaceMatrix);

    meshes[0]->Draw(*shadowShader, 0);
    
    if (showSuzanne) meshes[1]->Draw(*shadowShader, 0);
    if (showCube) meshes[2]->Draw(*shadowShader, 0);
    if (showSphere) meshes[3]->Draw(*shadowShader, 0);
    
    if(player) player->Draw(*shadowShader);

    glDisable(GL_CULL_FACE);
    shadowShader->SetFloat("time", glfwGetTime());
    
    shadowShader->SetFloat("collisionRadius", 0.7f);
    if(treeMesh) treeMesh->DrawInstanced(*shadowShader, trees.size());
    
    shadowShader->SetFloat("collisionRadius", 0.0f);
    if(flowerMesh) flowerMesh->DrawInstanced(*shadowShader, flowers.size());
    
    shadowShader->SetFloat("collisionRadius", 0.8f);
    if(rockMesh) rockMesh->DrawInstanced(*shadowShader, rocks.size());
    
    shadowShader->SetFloat("collisionRadius", 1.0f);
    if(coinMesh) coinMesh->DrawInstanced(*shadowShader, collectibleMatrices.size());
    
    glEnable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::Render_to_PointShadowMap() {
    glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, 1.0f, shadowFarPlane);
    pointShadowShader->Use();
    pointShadowShader->SetFloat("farPlane", shadowFarPlane);
    pointShadowShader->SetFloat("time", glfwGetTime());
    glViewport(0, 0, 1024, 1024);
    glBindFramebuffer(GL_FRAMEBUFFER, pointShadowFBO);

    for (int i = 0; i < activeLightCount; i++) {
        if (i >= MAX_POINT_SHADOWS || sceneLights[i].isDirectional == 1) continue;

        glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, pointDepthCubeMaps[i], 0);
        glClear(GL_DEPTH_BUFFER_BIT);
        pointShadowShader->SetVec3("lightPos", sceneLights[i].Position);

        std::vector<glm::mat4> shadowTransforms;
        glm::vec3 lp = sceneLights[i].Position;
        shadowTransforms.push_back(shadowProj * glm::lookAt(lp, lp + glm::vec3( 1, 0, 0), glm::vec3(0,-1, 0)));
        shadowTransforms.push_back(shadowProj * glm::lookAt(lp, lp + glm::vec3(-1, 0, 0), glm::vec3(0,-1, 0)));
        shadowTransforms.push_back(shadowProj * glm::lookAt(lp, lp + glm::vec3( 0, 1, 0), glm::vec3(0, 0, 1)));
        shadowTransforms.push_back(shadowProj * glm::lookAt(lp, lp + glm::vec3( 0,-1, 0), glm::vec3(0, 0,-1)));
        shadowTransforms.push_back(shadowProj * glm::lookAt(lp, lp + glm::vec3( 0, 0, 1), glm::vec3(0,-1, 0)));
        shadowTransforms.push_back(shadowProj * glm::lookAt(lp, lp + glm::vec3( 0, 0,-1), glm::vec3(0,-1, 0)));

        for(int j=0; j<6; ++j) pointShadowShader->SetMat4("shadowMatrices[" + std::to_string(j) + "]", shadowTransforms[j]);
        for(auto mesh : meshes) {
             pointShadowShader->SetMat4("matModel", mesh->ModelMatrix);
             mesh->Draw(*pointShadowShader, 0);
        }
        
        if(player) player->Draw(*pointShadowShader);

        glDisable(GL_CULL_FACE);
        if(treeMesh) treeMesh->DrawInstanced(*pointShadowShader, trees.size());
        if(flowerMesh) flowerMesh->DrawInstanced(*pointShadowShader, flowers.size());
        if(rockMesh) rockMesh->DrawInstanced(*pointShadowShader, rocks.size());
        if(coinMesh) coinMesh->DrawInstanced(*pointShadowShader, collectibleMatrices.size());
        glEnable(GL_CULL_FACE);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::Render_to_Minimap() {
    const int MINIMAP_SIZE = 256;
    glViewport(0, 0, MINIMAP_SIZE, MINIMAP_SIZE);
    glBindFramebuffer(GL_FRAMEBUFFER, minimapFBO);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::vec3 cameraPos = camera->GetPositionFromView(camera->GetViewMatrix());
    glm::vec3 topViewPos = glm::vec3(cameraPos.x, 30.0f, cameraPos.z); 
    glm::mat4 minimapView = glm::lookAt(topViewPos, cameraPos, glm::vec3(0.0f, 0.0f, -1.0f));
    glm::mat4 minimapProj = glm::ortho(-15.0f, 15.0f, -15.0f, 15.0f, 0.1f, 100.0f);

    mainShader->Use();
    RenderScene(*mainShader, minimapView, minimapProj);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Application::Render_on_Screen() {
    // 1. Renderowanie sceny do FBO (post-processing)
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    glViewport(0, 0, window->Width, window->Height);
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    mainShader->Use();

    glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)window->Width / (float)window->Height, 0.1f, 100.0f);
    
    // === LOGIKA KAMERY ===
    glm::mat4 view;
    int currentMode = (player == nullptr) ? 0 : cameraMode;

    if (currentMode == 0) {
        view = camera->GetViewMatrix();
    }
    else {
        glm::vec3 playerPos = player->Position;
        glm::vec3 playerDir = glm::normalize(player->Direction);

        if (currentMode == 1) { // TPS
            float dist = 12.0f;  
            float height = 8.0f; 
            
            glm::vec3 camPos = playerPos - (playerDir * dist) + glm::vec3(0.0f, height, 0.0f);
            glm::vec3 target = playerPos + glm::vec3(0.0f, 3.0f, 0.0f);
            camPos.y -= camera->RotateX * 5.0f;

            view = glm::lookAt(camPos, target, glm::vec3(0.0f, 1.0f, 0.0f));
        }
        else if (currentMode == 2) { // FPS
            glm::vec3 eyePos = playerPos + glm::vec3(0.0f, 3.5f, 0.0f);
            eyePos += playerDir * 1.2f;

            glm::vec3 lookDir = playerDir;
            lookDir.y = sin(camera->RotateX); 
            lookDir = glm::normalize(lookDir);

            view = glm::lookAt(eyePos, eyePos + lookDir, glm::vec3(0.0f, 1.0f, 0.0f));
        }
    }

    glm::vec3 cameraPos = camera->GetPositionFromView(view);

    mainShader->SetMat4("matProj", projection);
    mainShader->SetMat4("matView", view);
    mainShader->SetMat4("lightSpaceMatrix", lightSpaceMatrix);
    mainShader->SetVec3("cameraPos", cameraPos);
    mainShader->SetInt("SpecModel", specModel);
    mainShader->SetInt("UnlitMode", unlitMode);
    mainShader->SetFloat("farPlane", shadowFarPlane);
    mainShader->SetBool("isFlashlight", isFlashlightMode);
    mainShader->SetBool("UseEnvironmentMap", enableEnvironmentMapping);
    mainShader->SetFloat("reflectionStrength", reflectionStrength);
    mainShader->SetInt("reflectiveObjectIndex", reflectiveObjectIndex);
    mainShader->SetInt("activeLightCount", activeLightCount);

    for (int i = 0; i < sceneLights.size(); i++) {
        std::string base = "lights[" + std::to_string(i) + "]";
        mainShader->SetVec3(base + ".Ambient",      sceneLights[i].Ambient);
        mainShader->SetVec3(base + ".Diffuse",      sceneLights[i].Diffuse);
        mainShader->SetVec3(base + ".Specular",     sceneLights[i].Specular);
        mainShader->SetVec3(base + ".Position",     sceneLights[i].Position);
        mainShader->SetVec3(base + ".Direction",    sceneLights[i].Direction);
        mainShader->SetVec3(base + ".Attenuation",  sceneLights[i].Attenuation);
        mainShader->SetInt (base + ".isDirectional", sceneLights[i].isDirectional);
    }

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    mainShader->SetInt("shadowMap", 1);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envMapColorTexture);
    mainShader->SetInt("envMap", 3);

    int startSlot = 5; 
    for(int i = 0; i < MAX_POINT_SHADOWS; i++) {
        glActiveTexture(GL_TEXTURE0 + startSlot + i);
        glBindTexture(GL_TEXTURE_CUBE_MAP, pointDepthCubeMaps[i]);
        mainShader->SetInt("pointShadowMaps[" + std::to_string(i) + "]", startSlot + i);
    }

    RenderScene(*mainShader, view, projection);

    if (showLightMarker) {
        mainShader->SetBool("RenderLightSource", true);
        for(int i = 0; i < activeLightCount; i++) {
            if (i == 0 && isFlashlightMode) continue;
            if (sceneLights[i].isDirectional == 0 || i == 0) {
                glm::mat4 oldModel = meshes[3]->ModelMatrix;
                meshes[3]->ModelMatrix = glm::translate(glm::mat4(1.0f), sceneLights[i].Position);
                meshes[3]->ModelMatrix = glm::scale(meshes[3]->ModelMatrix, i==0 && isCampfireMode ? glm::vec3(0.4f, 0.1f, 0.4f) : glm::vec3(0.2f));
                
                mainShader->SetVec3("LightSourceColor", sceneLights[i].Diffuse);
                mainShader->SetInt("CurrentObject", -1);
                meshes[3]->Draw(*mainShader, 0);
                meshes[3]->ModelMatrix = oldModel;
            }
        }
        mainShader->SetBool("RenderLightSource", false);
    }

    if (!skyboxes.empty() && currentSkyboxIndex >= 0 && currentSkyboxIndex < skyboxes.size()) {
        skyboxes[currentSkyboxIndex]->Draw(view, projection);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // 2. Rysowanie Quada Post-Processingu (FBO -> Ekran)
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    postShader->Use();
    postShader->SetInt("postProcessMode", currentPostProcessMode);
    postShader->SetBool("showFrame", showFrameOverlay);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texColorBuffer);
    if (frameTexture) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, frameTexture->ID);
        postShader->SetInt("frameTexture", 1);
    }

    glBindVertexArray(quadVAO);
    glDisable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glEnable(GL_DEPTH_TEST);

    if (showMinimap) RenderMinimapOverlay();

    // 3. RYSOWANIE TEKSTU (UI) - Na wierzchu
    if (textRenderer) {
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        float bottomMargin = 25.0f; 
        float leftMargin = 25.0f;   
        
        // 1. PUNKTY
        std::string scoreText = "Punkty: " + std::to_string(score) + " / " + std::to_string(totalCoinsToWin);
        textRenderer->RenderText(scoreText, leftMargin, bottomMargin, 1.0f, glm::vec3(1.0f, 0.8f, 0.2f)); 

        // 2. FPS
        std::string fpsText = "FPS: " + std::to_string(currentFPS);
        float spacing = 350.0f; 
        textRenderer->RenderText(fpsText, leftMargin + spacing, bottomMargin, 0.8f, glm::vec3(0.0f, 1.0f, 0.0f));

        // 3. TIMER (Dół, obok minimapy)
        int minutes = (int)gameTimer / 60;
        int seconds = (int)gameTimer % 60;
        std::string timeStr = (minutes < 10 ? "0" : "") + std::to_string(minutes) + ":" + 
                              (seconds < 10 ? "0" : "") + std::to_string(seconds);
        std::string timerText = "Czas: " + timeStr;
        
        // Minimapa zajmuje ok. 266 pikseli od prawej krawędzi.
        // Umieszczamy timer po jej lewej stronie.
        // window->Width - 480.0f daje bezpieczny margines.
        float timerX = window->Width - 540.0f; 
        
        // Kolor jasnoniebieski: (0.5, 0.8, 1.0)
        // Y = 25.0f (dół ekranu, tak jak punkty)
        textRenderer->RenderText(timerText, timerX, 25.0f, 1.0f, glm::vec3(0.5f, 0.8f, 1.0f));

        // 4. KOMUNIKATY KOŃCOWE (Środek ekranu)
        if (isGameOver) {
            std::string msg = "Game Over";
            float scale = 2.0f;
            
            // Oblicz rzeczywistą szerokość tekstu
            float textWidth = 0.0f;
            for (char c : msg) {
                if (textRenderer->Characters.count(c)) {
                    textWidth += (textRenderer->Characters[c].Advance >> 6) * scale;
                }
            }
            
            float centerX = (window->Width - textWidth) / 2.0f;
            float centerY = window->Height / 2.0f;
            textRenderer->RenderText(msg, centerX, centerY, scale, glm::vec3(1.0f, 0.0f, 0.0f));
        }
        else if (isGameWon) {
            std::string msg = "You're the Winner!!!";
            float scale = 2.0f;
            
            // Oblicz rzeczywistą szerokość tekstu
            float textWidth = 0.0f;
            for (char c : msg) {
                if (textRenderer->Characters.count(c)) {
                    textWidth += (textRenderer->Characters[c].Advance >> 6) * scale;
                }
            }
            
            float centerX = (window->Width - textWidth) / 2.0f;
            float centerY = window->Height / 2.0f;
            textRenderer->RenderText(msg, centerX, centerY, scale, glm::vec3(0.0f, 1.0f, 0.0f));
        }
        
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }
}

void Application::RenderMinimapOverlay() {
    const int MINIMAP_SIZE = 256;
    const int MINIMAP_MARGIN = 10;
    const int BORDER_WIDTH = 4;
    // Minimapa w prawym dolnym rogu (bo Y = margin) przy domyślnym viewport (0,0 bottom-left)
    int minimapX = window->Width - MINIMAP_SIZE - MINIMAP_MARGIN;
    int minimapY = MINIMAP_MARGIN;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    glViewport(minimapX - BORDER_WIDTH, minimapY - BORDER_WIDTH, MINIMAP_SIZE + 2 * BORDER_WIDTH, MINIMAP_SIZE + 2 * BORDER_WIDTH);
    postShader->Use();
    postShader->SetInt("postProcessMode", 3);
    postShader->SetBool("showFrame", false);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, minimapTexture);
    postShader->SetInt("screenTexture", 0);
    glBindVertexArray(quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glViewport(minimapX, minimapY, MINIMAP_SIZE, MINIMAP_SIZE);
    postShader->Use();
    postShader->SetInt("postProcessMode", 0);
    postShader->SetBool("showFrame", false);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, minimapTexture);
    postShader->SetInt("screenTexture", 0);
    glBindVertexArray(quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glViewport(0, 0, window->Width, window->Height);
}

void Application::OnMouseMove(double xpos, double ypos) {
    if (isMousePressed) {
        float xoffset = (float)(xpos - lastMouseX);
        float yoffset = (float)(ypos - lastMouseY);
        float sensitivity = 0.2f; 

        if (cameraMode == 0) {
            float xoffNorm = xoffset / window->Width;
            float yoffNorm = yoffset / window->Height;
            if (glfwGetMouseButton(window->Handle, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
                camera->RotateX -= 2.0f * yoffNorm;
                camera->RotateY += 2.0f * (xoffNorm * -1.0f);
            } else {
                camera->RotateX += yoffNorm;
                camera->RotateY += xoffNorm;
            }
        }
        else {
            if (player) {
                player->Rotate(-xoffset * sensitivity);
            }
            camera->RotateX -= yoffset * sensitivity * 0.01f;
            if(camera->RotateX > 1.5f) camera->RotateX = 1.5f;
            if(camera->RotateX < -1.5f) camera->RotateX = -1.5f;
        }
    }
    lastMouseX = xpos;
    lastMouseY = ypos;
}

void Application::OnScroll(double yoffset) { camera->ProcessScroll((float)yoffset); }

void Application::OnMouseButton(int button, int action) {
    if (action == GLFW_PRESS && !ImGui::GetIO().WantCaptureMouse) {
        isMousePressed = true;
        glfwGetCursorPos(window->Handle, &lastMouseX, &lastMouseY);
    } else if (action == GLFW_RELEASE) isMousePressed = false;
}

void Application::OnKey(int key, int action) {
    if (action == GLFW_PRESS) {
        if(key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window->Handle, true);
        if(key == GLFW_KEY_B) specModel = 1;
        if(key == GLFW_KEY_P) specModel = 0;
        if(key == GLFW_KEY_SPACE) animationEnabled = !animationEnabled;
    }
}

bool Application::CheckCollision(const glm::vec3& position, float radius) {
    for(const auto& tree : treeCollisions) {
        float distance = glm::length(glm::vec2(position.x - tree.position.x, 
                                                position.z - tree.position.z));
        if(distance < (radius + tree.radius)) {
            return true; 
        }
    }
    for(const auto& rock : rockCollisions) {
        float distance = glm::length(glm::vec2(position.x - rock.position.x, 
                                                position.z - rock.position.z));
        if(distance < (radius + rock.radius)) {
            return true; 
        }
    }
    return false; 
}