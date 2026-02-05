#version 330 core
out vec4 FragColor;

in vec2 UV;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D myTexture;
uniform vec3 lightPos;
uniform vec3 lightColor;

void main() {
    // Proste oświetlenie Lambertowskie, aby obiekty w odbiciu nie były czarne
    vec3 color = texture(myTexture, UV).rgb;
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.2); // 0.2 to ambient
    
    FragColor = vec4(color * lightColor * diff, 1.0);
}