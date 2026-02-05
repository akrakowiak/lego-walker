[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/Nx1EB75M)


# LEGO Walker - OpenGL 3D Game Engine

**LEGO Walker** is a custom-built 3D game engine and platformer demo written in C++ using modern OpenGL (4.5 Core Profile). The project demonstrates advanced rendering techniques, physics-based terrain interaction, and a complete game loop with UI integration.

##  Key Features

###  Rendering & Graphics

- **Advanced Lighting System:**
    
    - Support for **Blinn-Phong** and **Phong** lighting models (Switchable at runtime).
        
    - **Multiple Light Types:** Directional (Sun), Point lights, and Spotlights (Flashlight).
        
        
        
    - **Light Attenuation:** Realistic distance-based light falloff.
        
- **Shadows:**
    
    - **Directional Shadow Mapping** for sunlight.
        
        
        
    - **Omnidirectional Point Shadows** using depth cubemaps for point lights.
        
        
        
    - **PCF (Percentage-Closer Filtering)** for softer shadow edges.
        
- **Instanced Rendering:** Optimized rendering for thousands of vegetation objects (trees, flowers) and scene items (rocks, coins) using `glDrawArraysInstanced`.
    
- **Vertex Shader Animation:** GPU-based wind animation for vegetation (swaying effect) based on time and UV coordinates.
    
    
    
- **Post-Processing:** Framebuffer-based effects including **Inversion**, **Sharpening** (Kernel Convolution), and UI overlays.
    
    
    
- **Environment Mapping:** Dynamic cubemap generation for real-time reflections on specific objects (water/metallic surfaces).
    
- **Skybox:** Support for high-quality cubemap skyboxes (Day/Night cycles).
    

###  Gameplay & Physics

- **Terrain Physics:** Barycentric coordinate system to calculate exact terrain height, allowing the player to walk smoothly on uneven meshes.
    
    
    
- **Collision Detection:**
    
    - Radius-based collision detection for static objects (trees, rocks).
        
        
        
    - **Visual Feedback:** Shader-based red pulse highlighting on objects when a collision occurs.
        
        
        
- **Game Loop:** Coin collection objective with a countdown timer, victory condition, and "Game Over" state.
    
- **Camera Systems:**
    
    - **TPS:** Third-Person Follow Camera (Default).
        
    - **FPS:** First-Person View.
        
    - **Static/Orbit:** Free camera for scene inspection.
        

###  UI & Tools

- **ImGui Integration:** Full debugging control panel to modify lighting, toggle effects, switch shaders, and change scenes at runtime.
    
- **Text Rendering:** FreeType-based text engine for HUD (Score, FPS, Timer).
    
- **Minimap:** Real-time top-down view rendered to a texture and displayed on the HUD.
    

##  Controls

### Keyboard & Mouse

| **Key / Input** | **Action**                                  |
| --------------- | ------------------------------------------- |
| **W, A, S, D**  | Move Player / Rotate Player in FPS/TPS mode |
| **Mouse**       | Rotate Camera in Orbital mode               |
| **Wheel Mouse** | Moving Camera away in Orbital mode          |
| **B**           | Blinn-Phong mode                            |
| **P**           | Phong mode                                  |
| **Esc**         | Exit Game                                   |

### Debug / UI Controls (ImGui)

- **Camera Mode:** Switch between Static, TPS, and FPS.
    
- **Lighting:** Toggle Flashlight, Campfire mode, or edit specific light colors/positions.
    
- **Post-Processing:** Enable Inversion, Sharpening, or Frame Overlay.
    
- **Scene:** Switch between different terrain levels.
    

##  Project Architecture

The project is structured into distinct modules:

- **Core:**
    
    - `Application`: Main game loop, manages state, time, and scene initialization.
        
    - `Window`: Wraps GLFW window creation and event callbacks.
        
- **Graphics:**
    
    - `Shader`: Handles GLSL compilation and uniform management.
        
    - `Mesh`: Handles VAO/VBO setup, texture loading, and **Instancing** setup.
        
    - `Texture` & `CSkyBox`: Image resource management.
        
- **Logic:**
    
    - `CPlayer`: Handles player movement vectors and input processing.
        
    - `CGround`: Calculates height at specific (x,z) coordinates using triangle geometry.
        
- **Shaders (GLSL):**
    
    - `vertex.glsl` / `fragment.glsl`: Uber-shaders handling lighting, shadows, and material properties.
        
    - `shadow_*` / `point_shadow_*`: Depth map generation.
        
    - `post_*`: Screen-space effects.
        

##  Dependencies

To build this project, you need the following libraries:

- **GLFW** (Windowing & Input)
    
- **GLAD** (OpenGL Loader)
    
- **GLM** (Mathematics)
    
- **ImGui** (User Interface)
    
- **FreeType** (Font Rendering)
    
- **stb_image** (Image Loading - included)
    

##  Setup & Build

- Ensure you have a C++ compiler supporting C++17.
    
- Install the dependencies listed above.
    
- **Visual Studio Code:** It is recommended to use Visual Studio Code for this project. Install the **C/C++** extension (by Microsoft) for IntelliSense and debugging, and the **Code Runner** extension for quick execution.
    
- Link the libraries in your build system (CMake/Visual Studio).
    
- Ensure the `assets/` and `shaders/` directories are in the executable's working directory.
    
- Run the application.
