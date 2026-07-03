#version 330 core
out vec4 FragColor;

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform Material material;
uniform Light light;
uniform vec3 tintColor;
uniform float specularStrength;

void main()
{
    vec3 diffuseTex = texture(material.diffuse, TexCoords).rgb * tintColor;
    vec3 specularTex = texture(material.specular, TexCoords).rgb;

    // Luz ambiental: deja visible el objeto aun cuando la luz queda detras.
    vec3 ambient = light.ambient * diffuseTex;

    // Luz difusa: depende del angulo entre normal y direccion hacia la luz.
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = light.diffuse * diff * diffuseTex;

    // Luz especular del modelo de Phong: brillo segun luz, normal y camara.
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 specular = light.specular * spec * specularTex * specularStrength;

    FragColor = vec4(ambient + diffuse + specular, 1.0);
}
