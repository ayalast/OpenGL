#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/shader_s.h>

#define STB_IMAGE_IMPLEMENTATION
#include <learnopengl/stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);
unsigned int loadTexture(const char* path);

const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 1000;

// Variables globales
int activeTextureSet = 0; // 0 = set 1, 1 = set 2

// Estado de la primera figura
float autoPosX1 = -0.3f;
float autoPosY1 = 0.2f;
float autoDirX1 = 0.45f; // Velocidad X
float autoDirY1 = 0.35f; // Velocidad Y
float autoAngle1 = 0.0f;
float autoScale1 = 0.65f;

// Estado de la segunda figura
float autoPosX2 = 0.3f;
float autoPosY2 = -0.2f;
float autoDirX2 = -0.38f;
float autoDirY2 = 0.48f;
float autoAngle2 = 45.0f;
float autoScale2 = 0.65f;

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

// Coordenadas del perro de tangram
const std::array<SourceVertex, 27> sourceVertices = {{
    // Triángulo grande A - Grupo 0
    {-0.8828067577869f,  0.4599085517077f, 0.0f, 0.95f, 0.75f, 0.20f, 0},
    {-0.2842956833411f,  0.4598783843150f, 0.0f, 0.95f, 0.75f, 0.20f, 0},
    {-0.2840714571707f, -0.1393690759990f, 0.0f, 0.95f, 0.75f, 0.20f, 0},

    // Triángulo grande B - Grupo 1
    {-0.2310734458562f,  0.1962719329387f, 0.0f, 0.35f, 0.75f, 0.45f, 1},
    { 0.3814704752550f,  0.1960786885105f, 0.0f, 0.35f, 0.75f, 0.45f, 1},
    { 0.3798391677799f, -0.4137413943852f, 0.0f, 0.35f, 0.75f, 0.45f, 1},

    // Triángulo mediano - Grupo 0
    {-0.2839120841501f,  0.2485053164476f, 0.0f, 0.60f, 0.80f, 0.25f, 0},
    { 0.1371311308663f, -0.1713326036327f, 0.0f, 0.60f, 0.80f, 0.25f, 0},
    {-0.2840544855538f, -0.1712748921075f, 0.0f, 0.60f, 0.80f, 0.25f, 0},

    // Triángulo pequeño A - Grupo 0
    {-0.3793670203511f, -0.1713706366934f, 0.0f, 0.30f, 0.55f, 0.90f, 0},
    {-0.0695584810984f, -0.1718351846244f, 0.0f, 0.30f, 0.55f, 0.90f, 0},
    {-0.3795709623708f, -0.4829744867909f, 0.0f, 0.30f, 0.55f, 0.90f, 0},

    // Triángulo pequeño B - Grupo 1
    {-0.0617125898958f, -0.4135340844388f, 0.0f, 0.90f, 0.55f, 0.25f, 1},
    { 0.3798391677799f, -0.4137413943852f, 0.0f, 0.90f, 0.55f, 0.25f, 1},
    { 0.1590651864548f, -0.1936112197482f, 0.0f, 0.90f, 0.55f, 0.25f, 1},

    // Cabeza - Grupo 0
    {-0.9660000000000f,  0.1200000000000f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
    {-0.7560000000000f,  0.3320000000000f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
    {-0.5391318275819f,  0.1148021462078f, 0.0f, 0.90f, 0.35f, 0.35f, 0},

    {-0.9660000000000f,  0.1200000000000f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
    {-0.5391318275819f,  0.1148021462078f, 0.0f, 0.90f, 0.35f, 0.35f, 0},
    {-0.7500150173754f, -0.0970786637247f, 0.0f, 0.90f, 0.35f, 0.35f, 0},

    // Cola - Grupo 1
    { 0.3814704752550f,  0.1960786885105f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
    { 0.7859972306459f,  0.0606305447010f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
    { 0.5117865021522f, -0.0866977553173f, 0.0f, 0.40f, 0.40f, 0.75f, 1},

    { 0.5117865021522f, -0.0866977553173f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
    { 0.7859972306459f,  0.0606305447010f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
    { 0.9238407708505f, -0.2228829241728f, 0.0f, 0.40f, 0.40f, 0.75f, 1},
}};

// Obtener límites de la figura en coordenadas NDC
void getNDCBounds(const glm::mat4& transform, float& minX, float& maxX, float& minY, float& maxY)
{
    minX = 1e9f;
    maxX = -1e9f;
    minY = 1e9f;
    maxY = -1e9f;
    for (const auto& v : sourceVertices)
    {
        glm::vec4 localPos(v.x, v.y, v.z, 1.0f);
        glm::vec4 projectedPos = transform * localPos;
        if (projectedPos.x < minX) minX = projectedPos.x;
        if (projectedPos.x > maxX) maxX = projectedPos.x;
        if (projectedPos.y < minY) minY = projectedPos.y;
        if (projectedPos.y > maxY) maxY = projectedPos.y;
    }
}

int main()
{
    std::cout << "Computacion Grafica - Tarea B2T2\n";
    std::cout << "Estudiante: Bryan Steeven Ayala Pabon - 0402059521\n\n";
    std::cout << "Controles:\n";
    std::cout << "- [1]: Set de texturas Cyber/Cosmic.\n";
    std::cout << "- [2]: Set de texturas Hojas/Citricos.\n";
    std::cout << "- [ESC]: Cerrar programa.\n\n";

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
        "Tarea B2T2 - Bryan Steeven Ayala Pabon - 0402059521",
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
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    Shader ourShader("shaders/vertexshader_b2t2.vs", "shaders/fragmentshader_b2t2.fs");

    // Límites por grupo para coordenadas de textura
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

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(3);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    stbi_set_flip_vertically_on_load(true);
    
    // Cargar texturas
    unsigned int texture1 = loadTexture("textures/new_texture1.png");
    unsigned int texture2 = loadTexture("textures/new_texture2.png");
    unsigned int texture3 = loadTexture("textures/new_texture3.png");
    unsigned int texture4 = loadTexture("textures/new_texture4.png");

    ourShader.use();
    ourShader.setInt("texture1", 0);
    ourShader.setInt("texture2", 1);
    ourShader.setInt("texture3", 2);
    ourShader.setInt("texture4", 3);

    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // Fondo
        glClearColor(0.11f, 0.13f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Enlazar texturas
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture1);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texture2);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, texture3);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, texture4);

        ourShader.use();
        ourShader.setInt("uTextureSet", activeTextureSet);
        unsigned int transformLoc = glGetUniformLocation(ourShader.ID, "transform");

        // Obtener tamaño actual del framebuffer y calcular aspecto para corregir estiramiento
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (width > 0 && height > 0) ? (float)width / (float)height : 1.0f;

        // --- FIGURA 1 ---
        // Movimiento tentativo
        autoPosX1 += autoDirX1 * deltaTime;
        autoPosY1 += autoDirY1 * deltaTime;

        // Rotación y efecto respiración
        autoAngle1 += 45.0f * deltaTime;
        autoScale1 = 0.55f + sin(currentFrame * 2.0f) * 0.05f;

        // Matriz de transformación temporal para chequear colisiones
        glm::mat4 transform1 = glm::mat4(1.0f);
        if (aspect > 1.0f)
            transform1 = glm::scale(transform1, glm::vec3(1.0f / aspect, 1.0f, 1.0f));
        else
            transform1 = glm::scale(transform1, glm::vec3(1.0f, aspect, 1.0f));
        transform1 = glm::translate(transform1, glm::vec3(autoPosX1, autoPosY1, 0.0f));
        transform1 = glm::rotate(transform1, glm::radians(autoAngle1), glm::vec3(0.0f, 0.0f, 1.0f));
        transform1 = glm::scale(transform1, glm::vec3(autoScale1, autoScale1, autoScale1));

        // Obtener límites de la figura en pantalla
        float minX1, maxX1, minY1, maxY1;
        getNDCBounds(transform1, minX1, maxX1, minY1, maxY1);

        // Control de límites en X
        if (minX1 < -1.0f)
        {
            if (autoDirX1 < 0.0f) autoDirX1 = -autoDirX1;
            float factor = (aspect > 1.0f) ? aspect : 1.0f;
            autoPosX1 += (-1.0f - minX1) * factor;
        }
        else if (maxX1 > 1.0f)
        {
            if (autoDirX1 > 0.0f) autoDirX1 = -autoDirX1;
            float factor = (aspect > 1.0f) ? aspect : 1.0f;
            autoPosX1 += (1.0f - maxX1) * factor;
        }

        // Control de límites en Y
        if (minY1 < -1.0f)
        {
            if (autoDirY1 < 0.0f) autoDirY1 = -autoDirY1;
            float factor = (aspect <= 1.0f) ? (1.0f / aspect) : 1.0f;
            autoPosY1 += (-1.0f - minY1) * factor;
        }
        else if (maxY1 > 1.0f)
        {
            if (autoDirY1 > 0.0f) autoDirY1 = -autoDirY1;
            float factor = (aspect <= 1.0f) ? (1.0f / aspect) : 1.0f;
            autoPosY1 += (1.0f - maxY1) * factor;
        }

        // Reconstrucción de matriz final con la posición corregida
        transform1 = glm::mat4(1.0f);
        if (aspect > 1.0f)
            transform1 = glm::scale(transform1, glm::vec3(1.0f / aspect, 1.0f, 1.0f));
        else
            transform1 = glm::scale(transform1, glm::vec3(1.0f, aspect, 1.0f));
        transform1 = glm::translate(transform1, glm::vec3(autoPosX1, autoPosY1, 0.0f));
        transform1 = glm::rotate(transform1, glm::radians(autoAngle1), glm::vec3(0.0f, 0.0f, 1.0f));
        transform1 = glm::scale(transform1, glm::vec3(autoScale1, autoScale1, autoScale1));

        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transform1));
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(sourceVertices.size()));

        // --- FIGURA 2 ---
        // Movimiento tentativo
        autoPosX2 += autoDirX2 * deltaTime;
        autoPosY2 += autoDirY2 * deltaTime;

        // Rotación y efecto respiración
        autoAngle2 += 35.0f * deltaTime;
        autoScale2 = 0.55f + cos(currentFrame * 1.5f) * 0.05f;

        // Matriz de transformación temporal para chequear colisiones
        glm::mat4 transform2 = glm::mat4(1.0f);
        if (aspect > 1.0f)
            transform2 = glm::scale(transform2, glm::vec3(1.0f / aspect, 1.0f, 1.0f));
        else
            transform2 = glm::scale(transform2, glm::vec3(1.0f, aspect, 1.0f));
        transform2 = glm::translate(transform2, glm::vec3(autoPosX2, autoPosY2, 0.0f));
        transform2 = glm::rotate(transform2, glm::radians(autoAngle2), glm::vec3(0.0f, 0.0f, 1.0f));
        transform2 = glm::scale(transform2, glm::vec3(autoScale2, autoScale2, autoScale2));

        // Obtener límites de la figura en pantalla
        float minX2, maxX2, minY2, maxY2;
        getNDCBounds(transform2, minX2, maxX2, minY2, maxY2);

        // Control de límites en X
        if (minX2 < -1.0f)
        {
            if (autoDirX2 < 0.0f) autoDirX2 = -autoDirX2;
            float factor = (aspect > 1.0f) ? aspect : 1.0f;
            autoPosX2 += (-1.0f - minX2) * factor;
        }
        else if (maxX2 > 1.0f)
        {
            if (autoDirX2 > 0.0f) autoDirX2 = -autoDirX2;
            float factor = (aspect > 1.0f) ? aspect : 1.0f;
            autoPosX2 += (1.0f - maxX2) * factor;
        }

        // Control de límites en Y
        if (minY2 < -1.0f)
        {
            if (autoDirY2 < 0.0f) autoDirY2 = -autoDirY2;
            float factor = (aspect <= 1.0f) ? (1.0f / aspect) : 1.0f;
            autoPosY2 += (-1.0f - minY2) * factor;
        }
        else if (maxY2 > 1.0f)
        {
            if (autoDirY2 > 0.0f) autoDirY2 = -autoDirY2;
            float factor = (aspect <= 1.0f) ? (1.0f / aspect) : 1.0f;
            autoPosY2 += (1.0f - maxY2) * factor;
        }

        // Reconstrucción de matriz final con la posición corregida
        transform2 = glm::mat4(1.0f);
        if (aspect > 1.0f)
            transform2 = glm::scale(transform2, glm::vec3(1.0f / aspect, 1.0f, 1.0f));
        else
            transform2 = glm::scale(transform2, glm::vec3(1.0f, aspect, 1.0f));
        transform2 = glm::translate(transform2, glm::vec3(autoPosX2, autoPosY2, 0.0f));
        transform2 = glm::rotate(transform2, glm::radians(autoAngle2), glm::vec3(0.0f, 0.0f, 1.0f));
        transform2 = glm::scale(transform2, glm::vec3(autoScale2, autoScale2, autoScale2));

        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transform2));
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

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_1 && action == GLFW_PRESS)
    {
        activeTextureSet = 0;
        std::cout << "[INFO] Set de Texturas: Cyber / Cosmic\n";
    }

    if (key == GLFW_KEY_2 && action == GLFW_PRESS)
    {
        activeTextureSet = 1;
        std::cout << "[INFO] Set de Texturas: Hojas / Citricos\n";
    }
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // Mapeamos el viewport a la ventana completa
    glViewport(0, 0, width, height);
}
