#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 ourColor;

uniform vec2 uOffset;

void main()
{
    // Escala de 0.75 y desplazamiento en diagonal
    gl_Position = vec4(aPos.x * 0.75f + uOffset.x, aPos.y * 0.75f + uOffset.y, aPos.z, 1.0f);
    ourColor = aColor;
}
