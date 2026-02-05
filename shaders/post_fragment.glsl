#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D screenTexture; // Wyrenderowana scena
uniform sampler2D frameTexture;  // Tekstura ramki (np. choinka)

uniform int postProcessMode; // 0 = Brak, 1 = Inwersja, 2 = Splot (Sharpen)
uniform bool showFrame;      // Czy nakładać ramkę

const float offset = 1.0 / 300.0; // Przesunięcie dla splotu (zależne od rozdzielczości)

void main()
{
    vec3 col = vec3(0.0);

    // --- TRYB 0: Zwykły (Brak efektu) ---
    if (postProcessMode == 0) {
        col = texture(screenTexture, TexCoords).rgb;
    }
    // --- TRYB 1: Inwersja (Prosty filtr) ---
    else if (postProcessMode == 1) {
        col = texture(screenTexture, TexCoords).rgb;
        col = 1.0 - col;
    }
    // --- TRYB 2: Wyostrzanie (Splot / Kernel) ---
    else if (postProcessMode == 2) {
        vec2 offsets[9] = vec2[](
            vec2(-offset,  offset), // top-left
            vec2( 0.0f,    offset), // top-center
            vec2( offset,  offset), // top-right
            vec2(-offset,  0.0f),   // center-left
            vec2( 0.0f,    0.0f),   // center-center
            vec2( offset,  0.0f),   // center-right
            vec2(-offset, -offset), // bottom-left
            vec2( 0.0f,   -offset), // bottom-center
            vec2( offset, -offset)  // bottom-right    
        );

        // Jądro splotu dla wyostrzania (Sharpen Kernel)
        float kernel[9] = float[](
            -1, -1, -1,
            -1,  9, -1,
            -1, -1, -1
        );

        vec3 sampleTex[9];
        for(int i = 0; i < 9; i++)
        {
            sampleTex[i] = vec3(texture(screenTexture, TexCoords.st + offsets[i]));
        }
        
        for(int i = 0; i < 9; i++)
            col += sampleTex[i] * kernel[i];
    }

    // --- DODATEK: RAMKA ---
    if (showFrame) {
        vec4 frameCol = texture(frameTexture, TexCoords);
        // Zakładamy, że ramka to PNG z przezroczystością (alpha)
        // Jeśli to JPG z czarnym tłem, można użyć: col = max(col, frameCol.rgb); (tryb Lighten)
        col = mix(col, frameCol.rgb, frameCol.a); 
    }

    FragColor = vec4(col, 1.0);
}