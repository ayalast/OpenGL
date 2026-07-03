#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/shader.h>
#include <learnopengl/camera.h>

#define STB_IMAGE_IMPLEMENTATION
#include <learnopengl/stb_image.h>

#include <cmath>
#include <iostream>
#include <vector>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
unsigned int loadTexture(const char* path, bool repeat = false);

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 3.0f, 8.5f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -22.0f);
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;
bool freeFly = true;
bool pauseAnimation = false;

struct UVRect { float u1, v1, u2, v2; };
struct HeadUV { UVRect front, back, left, right, bottom, top; };
struct DrawItem { glm::vec3 position; glm::vec3 scale; float rotationY; unsigned int texture; glm::vec3 tint; };


UVRect px(float x1, float y1, float x2, float y2, float w, float h)
{
    return { x1 / w, y1 / h, x2 / w, y2 / h };
}

void pushVertex(std::vector<float>& out, glm::vec3 p, float u, float v)
{
    out.push_back(p.x); out.push_back(p.y); out.push_back(p.z); out.push_back(u); out.push_back(v);
}

void addFace(std::vector<float>& out, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, const UVRect& r)
{

    pushVertex(out, a, r.u1, r.v2); pushVertex(out, b, r.u2, r.v2); pushVertex(out, c, r.u2, r.v1);
    pushVertex(out, c, r.u2, r.v1); pushVertex(out, d, r.u1, r.v1); pushVertex(out, a, r.u1, r.v2);
}

std::vector<float> buildHeadCube(const HeadUV& uv)
{
    std::vector<float> v;
    v.reserve(36 * 5);
    glm::vec3 A(-0.5f,-0.5f,-0.5f), B(0.5f,-0.5f,-0.5f), C(0.5f,0.5f,-0.5f), D(-0.5f,0.5f,-0.5f);
    glm::vec3 E(-0.5f,-0.5f, 0.5f), F(0.5f,-0.5f, 0.5f), G(0.5f,0.5f, 0.5f), H(-0.5f,0.5f, 0.5f);
    addFace(v, E, F, G, H, uv.front);  // cara frontal: ojos/boca
    addFace(v, B, A, D, C, uv.back);   // atras: cabello/parte posterior
    addFace(v, A, E, H, D, uv.left);   // lado izquierdo
    addFace(v, F, B, C, G, uv.right);  // lado derecho
    addFace(v, E, A, B, F, uv.bottom); // cuello/parte inferior
    addFace(v, H, G, C, D, uv.top);    // cabello arriba
    return v;
}

void setupMesh(unsigned int& VAO, unsigned int& VBO, const std::vector<float>& vertices)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void setupArrayCube(unsigned int& VAO, unsigned int& VBO, float* vertices, size_t size)
{
    std::vector<float> v(vertices, vertices + size / sizeof(float));
    setupMesh(VAO, VBO, v);
}

void drawVAO(Shader& shader, unsigned int VAO, int vertexCount, unsigned int texture, glm::vec3 position, glm::vec3 scale, float rotationY, glm::vec3 tint)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, scale);
    shader.setMat4("model", model);
    shader.setVec3("tintColor", tint);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
}

void drawCube(Shader& shader, unsigned int VAO, const DrawItem& item)
{
    drawVAO(shader, VAO, 36, item.texture, item.position, item.scale, item.rotationY, item.tint);
}

float atlasCubeVertices[] = {
    // Atlas b2t3_floor_grass_block.png: 3 columnas x 2 filas.
    // Sin flip vertical para no afectar las cabezas; por eso estos UVs usan v=0 como arriba del PNG.
    // SIDE = columnas izquierda/derecha de fila superior, TOP = centro superior, BOTTOM = centro inferior.
    // Front/back/lados: hierba arriba, tierra abajo.
    -0.5f,-0.5f,-0.5f, 0.000f,1.000f,  0.5f,-0.5f,-0.5f, 0.333f,1.000f,  0.5f, 0.5f,-0.5f, 0.333f,0.500f,
     0.5f, 0.5f,-0.5f, 0.333f,0.500f, -0.5f, 0.5f,-0.5f, 0.000f,0.500f, -0.5f,-0.5f,-0.5f, 0.000f,1.000f,
    -0.5f,-0.5f, 0.5f, 0.667f,1.000f,  0.5f,-0.5f, 0.5f, 1.000f,1.000f,  0.5f, 0.5f, 0.5f, 1.000f,0.500f,
     0.5f, 0.5f, 0.5f, 1.000f,0.500f, -0.5f, 0.5f, 0.5f, 0.667f,0.500f, -0.5f,-0.5f, 0.5f, 0.667f,1.000f,
    -0.5f, 0.5f, 0.5f, 0.000f,0.500f, -0.5f, 0.5f,-0.5f, 0.333f,0.500f, -0.5f,-0.5f,-0.5f, 0.333f,1.000f,
    -0.5f,-0.5f,-0.5f, 0.333f,1.000f, -0.5f,-0.5f, 0.5f, 0.000f,1.000f, -0.5f, 0.5f, 0.5f, 0.000f,0.500f,
     0.5f, 0.5f, 0.5f, 0.667f,0.500f,  0.5f, 0.5f,-0.5f, 1.000f,0.500f,  0.5f,-0.5f,-0.5f, 1.000f,1.000f,
     0.5f,-0.5f,-0.5f, 1.000f,1.000f,  0.5f,-0.5f, 0.5f, 0.667f,1.000f,  0.5f, 0.5f, 0.5f, 0.667f,0.500f,
    // Bottom: dirt, center bottom.
    -0.5f,-0.5f,-0.5f, 0.333f,1.000f,  0.5f,-0.5f,-0.5f, 0.667f,1.000f,  0.5f,-0.5f, 0.5f, 0.667f,0.500f,
     0.5f,-0.5f, 0.5f, 0.667f,0.500f, -0.5f,-0.5f, 0.5f, 0.333f,0.500f, -0.5f,-0.5f,-0.5f, 0.333f,1.000f,
    // Top: grass, center top.
    -0.5f, 0.5f,-0.5f, 0.333f,0.500f,  0.5f, 0.5f,-0.5f, 0.667f,0.500f,  0.5f, 0.5f, 0.5f, 0.667f,0.000f,
     0.5f, 0.5f, 0.5f, 0.667f,0.000f, -0.5f, 0.5f, 0.5f, 0.333f,0.000f, -0.5f, 0.5f,-0.5f, 0.333f,0.500f
};

float fullCubeVertices[] = {
    -0.5f,-0.5f,-0.5f,0,0, 0.5f,-0.5f,-0.5f,1,0, 0.5f,0.5f,-0.5f,1,1, 0.5f,0.5f,-0.5f,1,1, -0.5f,0.5f,-0.5f,0,1, -0.5f,-0.5f,-0.5f,0,0,
    -0.5f,-0.5f,0.5f,0,0, 0.5f,-0.5f,0.5f,1,0, 0.5f,0.5f,0.5f,1,1, 0.5f,0.5f,0.5f,1,1, -0.5f,0.5f,0.5f,0,1, -0.5f,-0.5f,0.5f,0,0,
    -0.5f,0.5f,0.5f,1,0, -0.5f,0.5f,-0.5f,1,1, -0.5f,-0.5f,-0.5f,0,1, -0.5f,-0.5f,-0.5f,0,1, -0.5f,-0.5f,0.5f,0,0, -0.5f,0.5f,0.5f,1,0,
    0.5f,0.5f,0.5f,1,0, 0.5f,0.5f,-0.5f,1,1, 0.5f,-0.5f,-0.5f,0,1, 0.5f,-0.5f,-0.5f,0,1, 0.5f,-0.5f,0.5f,0,0, 0.5f,0.5f,0.5f,1,0,
    -0.5f,-0.5f,-0.5f,0,1, 0.5f,-0.5f,-0.5f,1,1, 0.5f,-0.5f,0.5f,1,0, 0.5f,-0.5f,0.5f,1,0, -0.5f,-0.5f,0.5f,0,0, -0.5f,-0.5f,-0.5f,0,1,
    -0.5f,0.5f,-0.5f,0,1, 0.5f,0.5f,-0.5f,1,1, 0.5f,0.5f,0.5f,1,0, 0.5f,0.5f,0.5f,1,0, -0.5f,0.5f,0.5f,0,0, -0.5f,0.5f,-0.5f,0,1
};

HeadUV fryUV()
{

    const float W = 1320.0f, H = 1020.0f;

    return {
        px(723, 337, 963, 504, W, H),   // FRONT: cara Fry
        px(243, 337, 483, 504, W, H),   // BACK: posterior de cabeza/cabello
        px(483, 337, 723, 504, W, H),   // LEFT: oreja/lado izquierdo
        px(963, 337, 1203, 504, W, H),  // RIGHT: oreja/lado derecho
        px(723, 504, 963, 744, W, H),   // BOTTOM: parte inferior/cuello
        px(723, 98, 963, 337, W, H)
    };
}

HeadUV homerUV()
{

    const float W = 1023.0f, H = 810.0f;

    return {
        px(566, 258, 775, 400, W, H),   // FRONT: cara Homer dentro de la seccion de cabeza
        px(149, 258, 358, 400, W, H),   // BACK: posterior con cabello zig-zag
        px(358, 258, 566, 400, W, H),   // LEFT: oreja/lado izquierdo
        px(775, 258, 983, 400, W, H),   // RIGHT: oreja/lado derecho
        px(566, 400, 775, 610, W, H),   // BOTTOM
        px(566, 47, 775, 258, W, H)     // TOP: parte superior amarilla
    };
}

HeadUV floorUV()
{


    const float W = 555.0f, H = 395.0f;

    return {
        px(165, 134, 293, 262, W, H),  // FRONT/CENTER
        px(421, 134, 549, 262, W, H),  // BACK/FAR_RIGHT
        px(37, 134, 165, 262, W, H),   // LEFT
        px(293, 134, 421, 262, W, H),  // RIGHT
        px(165, 262, 293, 390, W, H),  // BOTTOM
        px(165, 6, 293, 134, W, H)     // TOP
    };
}


int main()
{
    std::cout << "Tarea B2T3 - Bryan Steeven Ayala Pabon - 202320321\n";
    std::cout << "Controles: WASD, mouse, SPACE, LEFT SHIFT, ESC.\n";


    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Tarea B2T3 - Bryan Steeven Ayala Pabon - 0402059521 - Codigo 202320321", NULL, NULL);
    if (!window) { std::cout << "Failed to create GLFW window" << std::endl; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cout << "Failed to initialize GLAD" << std::endl; return -1; }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    Shader shader("shaders/shader_b2t3_minecraft.vs", "shaders/shader_b2t3_minecraft.fs");
    shader.use(); shader.setInt("texture1", 0); shader.setBool("useFog", true);

    unsigned int atlasVAO, atlasVBO, cubeVAO, cubeVBO, fryVAO, fryVBO, homerVAO, homerVBO;
    std::vector<float> floorMesh = buildHeadCube(floorUV());
    setupMesh(atlasVAO, atlasVBO, floorMesh);
    setupArrayCube(cubeVAO, cubeVBO, fullCubeVertices, sizeof(fullCubeVertices));
    std::vector<float> fryMesh = buildHeadCube(fryUV());
    std::vector<float> homerMesh = buildHeadCube(homerUV());
    setupMesh(fryVAO, fryVBO, fryMesh);
    setupMesh(homerVAO, homerVBO, homerMesh);

    unsigned int floorTexture = loadTexture("textures/b2t3_floor_custom_papercraft_clean.png");
    unsigned int fryTexture = loadTexture("textures/b2t3_model_fry_texture3.png");
    unsigned int homerTexture = loadTexture("textures/b2t3_model_homer_texture7.png");

    std::vector<glm::vec3> floorBlocks;

    for (int z = -8; z <= 8; ++z)
        for (int x = -8; x <= 8; ++x)
            floorBlocks.push_back(glm::vec3((float)x, -0.55f, (float)z));

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime(); deltaTime = currentFrame - lastFrame; lastFrame = currentFrame;
        processInput(window);
        if (!freeFly) camera.Position.y = 2.2f;

        glClearColor(0.53f, 0.72f, 0.98f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        shader.use();
        int fbWidth, fbHeight; glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        float aspect = fbHeight > 0 ? (float)fbWidth / (float)fbHeight : (float)SCR_WIDTH / (float)SCR_HEIGHT;
        shader.setMat4("projection", glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f));
        shader.setMat4("view", camera.GetViewMatrix());

        for (const glm::vec3& p : floorBlocks)
            drawCube(shader, atlasVAO, { p, glm::vec3(1.0f), 0.0f, floorTexture, glm::vec3(1.0f) });

        float t = currentFrame;


        drawVAO(shader, fryVAO, 36, fryTexture,
            glm::vec3(-2.0f + std::sin(t * 1.00f) * 1.10f, 0.84f + 0.18f * std::abs(std::sin(t * 2.2f)), -1.0f + std::cos(t * 0.8f) * 0.45f),
            glm::vec3(1.25f), 12.0f * std::sin(t * 1.4f), glm::vec3(1.0f));
        drawVAO(shader, homerVAO, 36, homerTexture,
            glm::vec3(2.0f + std::cos(t * 0.95f) * 1.10f, 0.84f + 0.18f * std::abs(std::cos(t * 2.0f)), -0.8f + std::sin(t * 0.85f) * 0.45f),
            glm::vec3(1.25f), 180.0f + 14.0f * std::sin(t * 1.3f), glm::vec3(1.0f));


        glm::vec3 chaseCenter(0.0f, 0.0f, 2.6f);
        glm::vec3 frySmallPos = chaseCenter + glm::vec3(std::cos(t * 1.35f) * 1.15f, 0.0f, std::sin(t * 1.35f) * 0.85f);
        glm::vec3 homerSmallPos = chaseCenter + glm::vec3(std::cos(t * 1.35f + 1.35f) * 1.15f, 0.0f, std::sin(t * 1.35f + 1.35f) * 0.85f);
        drawVAO(shader, fryVAO, 36, fryTexture,
            glm::vec3(frySmallPos.x, 0.78f + 0.10f * std::abs(std::sin(t * 3.0f)), frySmallPos.z),
            glm::vec3(0.78f), -t * 77.0f, glm::vec3(1.0f));
        drawVAO(shader, homerVAO, 36, homerTexture,
            glm::vec3(homerSmallPos.x, 0.78f + 0.10f * std::abs(std::cos(t * 3.0f)), homerSmallPos.z),
            glm::vec3(0.78f), -t * 77.0f + 180.0f, glm::vec3(1.0f));

        glfwSwapBuffers(window); glfwPollEvents();
    }

    glDeleteVertexArrays(1, &atlasVAO); glDeleteVertexArrays(1, &cubeVAO); glDeleteVertexArrays(1, &fryVAO); glDeleteVertexArrays(1, &homerVAO);
    glDeleteBuffers(1, &atlasVBO); glDeleteBuffers(1, &cubeVBO); glDeleteBuffers(1, &fryVBO); glDeleteBuffers(1, &homerVBO);
    glfwTerminate(); return 0;
}

unsigned int loadTexture(const char* path, bool repeat)
{
    unsigned int textureID; glGenTextures(1, &textureID); glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    int width, height, nrChannels; stbi_set_flip_vertically_on_load(false);
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = GL_RGB; if (nrChannels == 1) format = GL_RED; else if (nrChannels == 4) format = GL_RGBA;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    }
    else
    {
        std::cout << "Failed to load texture: " << path << std::endl;
        const unsigned char fallback[] = {255, 0, 255, 255}; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
    }
    stbi_image_free(data); return textureID;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    camera.MovementSpeed = 4.5f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.Position.y += camera.MovementSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camera.Position.y -= camera.MovementSpeed * deltaTime;
}
void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = (float)xposIn, ypos = (float)yposIn;
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX; float yoffset = lastY - ypos; lastX = xpos; lastY = ypos; camera.ProcessMouseMovement(xoffset, yoffset);
}
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) { camera.ProcessMouseScroll((float)yoffset); }
