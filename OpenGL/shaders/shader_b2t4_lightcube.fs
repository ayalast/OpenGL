#version 330 core
out vec4 FragColor;

in vec3 LocalPos;

uniform vec3 lampColor;

void main()
{
    // Distancia desde el centro del cubo (rango ~0 a 0.5) para simular un foco encendido:
    // nucleo blanco brillante en el centro que cae a un halo calido en los bordes.
    float d = length(LocalPos) / 0.866; // 0.866 = esquina del cubo unitario
    float core = 1.0 - smoothstep(0.55, 1.0, d);

    vec3 glow = mix(lampColor, vec3(1.0), core);   // centro mas blanco
    glow *= 1.0 + core * 0.6;                       // sobreexponer el nucleo (bloom falso)

    FragColor = vec4(glow, 1.0);
}
