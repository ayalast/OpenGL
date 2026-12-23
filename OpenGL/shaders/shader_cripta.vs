#version 330 core
layout (location = 0) in vec3 aPos;   // Ranura 0: Posición del vértice
layout (location = 1) in vec3 aNormal; // Ranura 1: Normal del vértice

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 Normal;  // Salida al Fragment Shader (Normal corregida)
out vec3 FragPos; // Salida al Fragment Shader (Posición en coordenadas mundiales)

void main()
{
    // 1. Proyectamos el vértice en la pantalla (MVP)
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    
    // 2. Calculamos la posición del fragmento en el mundo 3D
    FragPos = vec3(model * vec4(aPos, 1.0));
    
    // 3. Corregimos la normal usando la matriz normal (inversa traspuesta del modelo)
    // Esto garantiza que la normal siga perpendicular al triángulo al rotarlo o escalarlo.
    Normal = mat3(transpose(inverse(model))) * aNormal;
}