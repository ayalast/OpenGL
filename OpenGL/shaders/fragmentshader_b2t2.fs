#version 330 core
out vec4 FragColor;

in vec3 VertexColor;
in vec2 TexST;
flat in int TexGroup;

uniform sampler2D texture1;
uniform sampler2D texture2;
uniform sampler2D texture3;
uniform sampler2D texture4;
uniform int uTextureSet;

void main()
{
    vec4 texColor;

    if (TexGroup == 0)
    {
        if (uTextureSet == 0)
            texColor = texture(texture1, TexST);
        else
            texColor = texture(texture3, TexST);
    }
    else
    {
        if (uTextureSet == 0)
            texColor = texture(texture2, TexST);
        else
            texColor = texture(texture4, TexST);
    }

    FragColor = texColor;
}
