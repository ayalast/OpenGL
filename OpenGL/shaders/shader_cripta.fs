#version 330 core
out vec4 FragColor;

in vec3 Normal;
in vec3 FragPos;

uniform vec3 color;      // Color base del objeto (verde o naranja)
uniform vec3 lightColor; // Color de la luz (blanca)
uniform vec3 lightPos;   // Posición de la linterna (cámara)
uniform vec3 lightDir;   // Dirección a la que apunta la linterna (camera.Front)
uniform vec3 viewPos;    // Posición de la cámara

// Cosenos de los ángulos límite precalculados en la CPU
uniform float cutOff;      
uniform float outerCutOff; 

void main()
{
    // --- 1. LUZ AMBIENTAL (Ambient) ---
    float ambientStrength = 0.1f;
    vec3 ambient = ambientStrength * lightColor;
    
    // --- 2. LUZ DIFUSA (Diffuse) ---
    vec3 norm = normalize(Normal);
    vec3 lightDirVec = normalize(lightPos - FragPos); // Dirección hacia la linterna
    float diff = max(dot(norm, lightDirVec), 0.0f);
    vec3 diffuse = diff * lightColor;
    
    // --- 3. LUZ ESPECULAR (Specular) ---
    float specularStrength = 0.5f;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDirVec, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0f), 32);
    vec3 specular = specularStrength * spec * lightColor;
    
    // =========================================================================
    // --- CÁLCULO DE LINTERNA (SPOTLIGHT) ---
    // =========================================================================
    // Calculamos el coseno del ángulo theta entre la dirección de la luz (hacia el fragmento)
    // y la dirección en la que apunta la linterna (-lightDirVec vs lightDir)
    float theta = dot(lightDirVec, normalize(-lightDir)); 
    
    // Suavizado de bordes (Soft Edges)
    float epsilon = cutOff - outerCutOff;
    float intensity = clamp((theta - outerCutOff) / epsilon, 0.0f, 1.0f);
    
    // Multiplicamos difusa y especular por la intensidad del cono de la linterna.
    // La luz ambiental se queda intacta para poder ver el contorno fuera de la linterna.
    diffuse *= intensity;
    specular *= intensity;
    
    // --- COMBINACIÓN FINAL ---
    vec3 result = (ambient + diffuse + specular) * color;
    FragColor = vec4(result, 1.0f);
}