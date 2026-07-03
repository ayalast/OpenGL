#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec2 aST;
layout (location = 3) in float aGroup;

out vec3 VertexColor;
out vec2 TexST;
flat out int TexGroup;

uniform mat4 transform;

void main()
{
    gl_Position = transform * vec4(aPos, 1.0);
    VertexColor = aColor;
    TexST = aST;
    TexGroup = int(aGroup + 0.5);
}
