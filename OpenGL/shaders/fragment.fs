#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in float FogDepth;

uniform sampler2D texture1;
uniform vec3 tintColor;
uniform bool useFog;

void main()
{
    vec4 texColor = texture(texture1, TexCoord);
    if (texColor.a < 0.1)
        discard;

    vec3 color = texColor.rgb * tintColor;
    if (useFog)
    {
        vec3 sky = vec3(0.53, 0.72, 0.98);
        float fog = clamp((FogDepth - 18.0) / 42.0, 0.0, 1.0);
        color = mix(color, sky, fog);
    }
    FragColor = vec4(color, texColor.a);
}
