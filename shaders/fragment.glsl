#version 330 core

out vec4 outColor;

in vec4 Position;
in vec2 UV;
in vec3 Normal;
in vec4 FragPosLightSpace;

// Odbieramy flagę kolizji z Vertex Shadera
in float vIsColliding; 

uniform vec3 cameraPos;
uniform sampler2D myTexture;

// --- Cienie ---
uniform sampler2D shadowMap;          // Cienie kierunkowe
uniform samplerCube pointShadowMaps[5]; // Cienie punktowe
uniform samplerCube envMap;           // Environment Map

uniform float farPlane;
uniform bool isFlashlight;
uniform bool UseEnvironmentMap;
uniform float reflectionStrength;
uniform int reflectiveObjectIndex;
uniform int CurrentObject;
uniform float time; // Czas potrzebny do pulsowania koloru

struct LightParam {
    vec3 Ambient;
    vec3 Diffuse;
    vec3 Specular;
    vec3 Attenuation;
    vec3 Position;
    vec3 Direction;
    int isDirectional; // 1 = Kierunkowe, 0 = Punktowe
};

struct MaterialParam {
    vec3 Ambient;
    vec3 Diffuse;
    vec3 Specular;
    float Shininess;
};

#define MAX_LIGHTS 8
uniform LightParam lights[MAX_LIGHTS];
uniform int activeLightCount;

uniform MaterialParam myMaterial;
uniform int SpecModel;
uniform int UnlitMode;
uniform bool RenderLightSource;
uniform vec3 LightSourceColor;

// --- FUNKCJE POMOCNICZE ---

float GetPointShadowDepth(int index, vec3 dir) {
    if (index == 0) return texture(pointShadowMaps[0], dir).r;
    if (index == 1) return texture(pointShadowMaps[1], dir).r;
    if (index == 2) return texture(pointShadowMaps[2], dir).r;
    if (index == 3) return texture(pointShadowMaps[3], dir).r;
    if (index == 4) return texture(pointShadowMaps[4], dir).r;
    return 1.0;
}

float CalculateDirectionalShadow(vec4 fragPosLightSpace, vec3 normal, vec3 lightDir) {
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if(projCoords.z > 1.0) return 0.0;
    
    float currentDepth = projCoords.z;
    float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.001);
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += currentDepth - bias > pcfDepth  ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

float CalculatePointShadow(int lightIndex, vec3 lightPos, vec3 fragPos) {
    vec3 fragToLight = fragPos - lightPos;
    float currentDepth = length(fragToLight);
    float closestDepth = GetPointShadowDepth(lightIndex, fragToLight) * farPlane;
    float bias = 0.1;
    return (currentDepth - bias > closestDepth) ? 1.0 : 0.0;
}

vec3 CalculateOneLight(LightParam light, vec3 N, vec3 V, vec3 FragPos, float shadowFactor, bool isFlashlightLogic) {
    vec3 L;
    if (light.isDirectional == 1) {
        if (isFlashlightLogic) 
             L = normalize(light.Position - FragPos); // Latarka
        else 
             L = normalize(-light.Direction); // Słońce
    } else {
        L = normalize(light.Position - FragPos); // Punktowe
    }

    // Diffuse
    float diff = max(dot(N, L), 0.0);
    
    // Specular
    float spec = 0.0;
    if (diff > 0.0) {
        if (SpecModel == 0) { // Phong
            vec3 R = reflect(-L, N);
            spec = pow(max(dot(R, V), 0.0), myMaterial.Shininess);
        } else { // Blinn-Phong
            vec3 H = normalize(L + V);
            spec = pow(max(dot(N, H), 0.0), myMaterial.Shininess);
        }
    }

    // Attenuation
    float attenuation = 1.0;
    if (light.isDirectional == 0 || isFlashlightLogic) {
        float d = length(light.Position - FragPos);
        attenuation = 1.0 / (light.Attenuation.x + light.Attenuation.y * d + light.Attenuation.z * d * d);
    }

    // Spotlight intensity (Latarka)
    float intensity = 1.0;
    if (isFlashlightLogic) {
        float theta = dot(L, normalize(-light.Direction));
        float epsilon = cos(radians(12.5)) - cos(radians(17.5));
        intensity = clamp((theta - cos(radians(17.5))) / epsilon, 0.0, 1.0);
    }

    vec3 ambient  = light.Ambient * myMaterial.Ambient;
    vec3 diffuse  = light.Diffuse * myMaterial.Diffuse * diff * intensity;
    vec3 specular = light.Specular * myMaterial.Specular * spec * intensity;
    
    return (ambient + (1.0 - shadowFactor) * (diffuse + specular)) * attenuation;
}

void main() {
    // 1. Obsługa UV dla sfery
    vec2 finalUV = UV;
    if (CurrentObject == 3) {
        finalUV.y = 1.0 - finalUV.y;
        vec2 centeredUV = finalUV - 0.5;
        float angle = 3.14159;
        float cosA = cos(angle); float sinA = sin(angle);
        vec2 rotatedUV;
        rotatedUV.x = centeredUV.x * cosA - centeredUV.y * sinA;
        rotatedUV.y = centeredUV.x * sinA + centeredUV.y * cosA;
        finalUV = rotatedUV + 0.5;
    }

    vec4 texColor = texture(myTexture, finalUV);
    if(texColor.a < 0.1) discard;
    
    // Rysowanie markera źródła światła (bez cieniowania)
    if (RenderLightSource) {
        outColor = vec4(LightSourceColor, 1.0);
        return;
    }

    // Tryb Unlit (tylko tekstura)
    if (UnlitMode == 1) {
        outColor = texColor;
        return;
    }

    vec3 N = normalize(Normal);
    vec3 V = normalize(cameraPos - Position.xyz);
    vec3 totalLight = vec3(0.0);
    
    // --- PĘTLA PO WSZYSTKICH AKTYWNYCH ŚWIATŁACH ---
    for(int i = 0; i < activeLightCount; i++) {
        float shadow = 0.0;
        
        // 1. Cienie KIERUNKOWE (Tylko dla światła 0)
        if (i == 0 && lights[0].isDirectional == 1) {
            vec3 L = isFlashlight ? normalize(lights[0].Position - Position.xyz) : normalize(-lights[0].Direction);
            shadow = CalculateDirectionalShadow(FragPosLightSpace, N, L);
        }
        // 2. Cienie PUNKTOWE (Dla pozostałych świateł, max 5 map)
        else if (lights[i].isDirectional == 0 && i < 5) {
            shadow = CalculatePointShadow(i, lights[i].Position, Position.xyz);
        }

        bool logicFlashlight = (i == 0 && isFlashlight);
        totalLight += CalculateOneLight(lights[i], N, V, Position.xyz, shadow, logicFlashlight);
    }

    vec3 objectColor = totalLight * texColor.rgb;

    // === PODŚWIETLENIE KOLIZJI ===
    // Jeśli obiekt jest oznaczony jako kolidujący, nakładamy czerwoną poświatę
    if (vIsColliding > 0.5) {
        // Pulsacja w czasie (sinus od 0.5 do 1.0)
        float pulse = sin(time * 10.0) * 0.5 + 0.5; 
        vec3 highlightColor = vec3(0.8, 0.1, 0.1); // Czerwony
        
        // Mixujemy oryginalny kolor z czerwonym. 
        // 0.6 * pulse oznacza, że czerwień nie przykryje tekstury całkowicie.
        objectColor = mix(objectColor, highlightColor, 0.6 * pulse);
    }

    // Environment Mapping (Odbicia)
    if (UseEnvironmentMap && CurrentObject == reflectiveObjectIndex) {
        vec3 I = normalize(Position.xyz - cameraPos);
        vec3 R = reflect(I, N);
        vec3 envColor = texture(envMap, R).rgb;
        outColor = vec4(mix(objectColor, envColor, reflectionStrength), 1.0);
    } else {
        outColor = vec4(objectColor, 1.0);
    }
}