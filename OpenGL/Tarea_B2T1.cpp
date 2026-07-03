#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <learnopengl/shader_s.h>

#define STB_IMAGE_IMPLEMENTATION
#include <learnopengl/stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
unsigned int loadTexture(const char* path);

const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 1000;

int activeTextureSet = 0; // 0 = texture1/texture2, 1 = texture3/texture4

struct SourceVertex
{
    float x;
    float y;
    float z;
    float r;
    float g;
    float b;
    int group;
};

int main()
{
    std::cout << "Tarea B2T1 - Bryan Steeven Ayala Pabon (0402059521)\n";
    std::cout << "Modelo: perro de tangram de B1P2 con dos grupos de texturas\n";
    std::cout << "Controles: [A] piedra/roca | [D] vegetacion/frutos | [ESC] salir\n\n";

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "Tarea B2T1 - Bryan Steeven Ayala Pabon - 0402059521",
        NULL,
        NULL
    );

    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    if (primaryMonitor != NULL)
    {
        const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);
        if (mode != NULL)
        {
            glfwSetWindowPos(window, (mode->width - SCR_WIDTH) / 2, (mode->height - SCR_HEIGHT) / 2);
        }
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    Shader ourShader("vertexshader.vs", "fragmentshader.fs");

    // Grupo 0: lado izquierdo/cuerpo principal. Grupo 1: lado derecho/cola.
    // Los valores s,t se calculan por grupo para que cada textura rellene su grupo completo.
    constexpr std::array<SourceVertex, 27> sourceVertices = {{
        // Triangulo grande A (G, H, I) - grupo 0
        {-0.8828067577869f,  0.4599085517077f, 0.0f, 0.95f, 0.75f, 0.20f, 0},
        {-0.2842956833411f,  0.4598783843150f, 0.0f, 0.95f, 0.75f, 0.20f, 0},
        {-0.2840714571707f, -0.1393690759990f, 0.0f, 0.95f, 0.75f, 0.20f, 0},

        // Triangulo grande B (P, Q, R) - grupo 1
        {-0.2310734458562f,  0.1962719329387f, 0.0f, 0.35f, 0.75f, 0.45f, 1},
        { 0.3814704752550f,  0.1960786885105f, 0.0f, 0.35f, 0.75f, 0.45f, 1},
        { 0.3798391677799f, -0.4137413943852f, 0.0f, 0.35f, 0.75f, 0.45f, 1},

        // Triangulo mediano (J, K, L) - grupo 0
        {-0.2839120841501f,  0.2485053164476f, 0.0f, 0.60f, 0.80f, 0.25f, 0},
        { 0.1371311308663f, -0.1713326036327f, 0.0f, 0.60f, 0.80f, 0.25f, 0},
        {-0.2840544855538f, -0.1712748921075f, 0.0f, 0.60f, 0.80f, 0.25f, 0},

        // Triangulo pequeno A (M, N, O) - grupo 0
        {-0.3793670203511f, -0.1713706366934f, 0.0f, 0.30f, 0.55f, 0.90f, 0},
        {-0.0695584810984f, -0.1718351846244f, 0.0f, 0.30f, 0.55f, 0.90f, 0},
        {-0.3795709623708f, -0.4829744867909f, 0.0f, 0.30f, 0.55f, 0.90f, 0},

        // Triangulo pequeno B (S, R, T) - grupo 1
        {-0.0617125898958f, -0.4135340844388f, 0.0f, 0.90f, 0.55f, 0.25f, 1},
        { 0.3798391677799f, -0.4137413943852f, 0.0f, 0.90f, 0.55f, 0.25f, 1},
        { 0.1590651864548f, -0.1936112197482f, 0.0f, 0.90f, 0.55f, 0.25f, 1},

        // Cabeza (cuadrado dividido en 2 triangulos) - grupo 0
        {-0.9660000000000f,  0.1200000000000f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
        {-0.7560000000000f,  0.3320000000000f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
        {-0.5391318275819f,  0.1148021462078f, 0.0f, 0.90f, 0.35f, 0.35f, 0},

        {-0.9660000000000f,  0.1200000000000f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
        {-0.5391318275819f,  0.1148021462078f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
        {-0.7500150173754f, -0.0970786637247f, 0.0f, 0.90f, 0.35f, 0.35f, 0},

        // Cola (paralelogramo dividido en 2 triangulos) - grupo 1
        { 0.3814704752550f,  0.1960786885105f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
        { 0.7859972306459f,  0.0606305447010f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
        { 0.5117865021522f, -0.0866977553173f, 0.0f, 0.40f, 0.40f, 0.75f, 1},

        { 0.5117865021522f, -0.0866977553173f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
        { 0.7859972306459f,  0.0606305447010f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
        { 0.9238407708505f, -0.2228829241728f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
    }};

    float minX[2] = { sourceVertices[0].x, sourceVertices[3].x };
    float maxX[2] = { sourceVertices[0].x, sourceVertices[3].x };
    float minY[2] = { sourceVertices[0].y, sourceVertices[3].y };
    float maxY[2] = { sourceVertices[0].y, sourceVertices[3].y };

    for (const SourceVertex& v : sourceVertices)
    {
        int g = v.group;
        minX[g] = std::min(minX[g], v.x);
        maxX[g] = std::max(maxX[g], v.x);
        minY[g] = std::min(minY[g], v.y);
        maxY[g] = std::max(maxY[g], v.y);
    }

    std::vector<float> vertices;
    vertices.reserve(sourceVertices.size() * 9);
    for (const SourceVertex& v : sourceVertices)
    {
        int g = v.group;
        float s = (v.x - minX[g]) / (maxX[g] - minX[g]);
        float t = (v.y - minY[g]) / (maxY[g] - minY[g]);

        vertices.insert(vertices.end(), {
            v.x, v.y, v.z,
            v.r, v.g, v.b,
            s, t,
            static_cast<float>(g)
        });
    }

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    const int stride = 9 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Coordenadas de textura en nomenclatura s,t.
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    stbi_set_flip_vertically_on_load(true);
    unsigned int texture1 = loadTexture("textures/texture1.jpg");
    unsigned int texture2 = loadTexture("textures/texture2.jpg");
    unsigned int texture3 = loadTexture("textures/texture3.jpg");
    unsigned int texture4 = loadTexture("textures/texture4.jpg");

    ourShader.use();
    ourShader.setInt("texture1", 0);
    ourShader.setInt("texture2", 1);
    ourShader.setInt("texture3", 2);
    ourShader.setInt("texture4", 3);
    ourShader.setFloat("uScale", 0.75f);

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.65f, 0.88f, 0.92f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture1);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texture2);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, texture3);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, texture4);

        float time = static_cast<float>(glfwGetTime());
        float offsetY = 1.55f - std::fmod(time * 0.45f, 3.10f);

        ourShader.use();
        ourShader.setInt("uTextureSet", activeTextureSet);
        ourShader.setFloat("uOffsetY", offsetY);

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(sourceVertices.size()));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteTextures(1, &texture1);
    glDeleteTextures(1, &texture2);
    glDeleteTextures(1, &texture3);
    glDeleteTextures(1, &texture4);

    glfwTerminate();
    return 0;
}

unsigned int loadTexture(const char* path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrChannels == 1)
            format = GL_RED;
        else if (nrChannels == 4)
            format = GL_RGBA;

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture: " << path << std::endl;
        const unsigned char fallback[] = { 255, 0, 255, 255 };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    stbi_image_free(data);

    return textureID;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        activeTextureSet = 0;

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        activeTextureSet = 1;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    int side = (width < height) ? width : height;
    glViewport((width - side) / 2, (height - side) / 2, side, side);
}
