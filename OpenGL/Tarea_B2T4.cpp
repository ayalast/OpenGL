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
unsigned int loadSolidTexture(unsigned char r, unsigned char g, unsigned char b);

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 3.5f, 9.5f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -20.0f);
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

struct UVRect { float u1, v1, u2, v2; };
struct HeadUV { UVRect front, back, left, right, bottom, top; };
struct DrawItem { glm::vec3 position; glm::vec3 scale; float rotationY; unsigned int texture; glm::vec3 tint; };

UVRect px(float x1, float y1, float x2, float y2, float w, float h)
{
    return { x1 / w, y1 / h, x2 / w, y2 / h };
}

void pushVertex(std::vector<float>& out, glm::vec3 p, glm::vec3 normal, float u, float v)
{
    // 8 floats por vertice: pos (3), normal (3), texCoords (2)
    out.push_back(p.x); out.push_back(p.y); out.push_back(p.z);
    out.push_back(normal.x); out.push_back(normal.y); out.push_back(normal.z);
    out.push_back(u); out.push_back(v);
}

void addFace(std::vector<float>& out, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 normal, const UVRect& r)
{
    pushVertex(out, a, normal, r.u1, r.v2); 
    pushVertex(out, b, normal, r.u2, r.v2); 
    pushVertex(out, c, normal, r.u2, r.v1);
    pushVertex(out, c, normal, r.u2, r.v1); 
    pushVertex(out, d, normal, r.u1, r.v1); 
    pushVertex(out, a, normal, r.u1, r.v2);
}

std::vector<float> buildHeadCube(const HeadUV& uv)
{
    std::vector<float> v;
    v.reserve(36 * 8);
    glm::vec3 A(-0.5f,-0.5f,-0.5f), B(0.5f,-0.5f,-0.5f), C(0.5f,0.5f,-0.5f), D(-0.5f,0.5f,-0.5f);
    glm::vec3 E(-0.5f,-0.5f, 0.5f), F(0.5f,-0.5f, 0.5f), G(0.5f,0.5f, 0.5f), H(-0.5f,0.5f, 0.5f);
    
    addFace(v, E, F, G, H, glm::vec3(0.0f, 0.0f, 1.0f), uv.front);   // cara frontal
    addFace(v, B, A, D, C, glm::vec3(0.0f, 0.0f, -1.0f), uv.back);   // atras
    addFace(v, A, E, H, D, glm::vec3(-1.0f, 0.0f, 0.0f), uv.left);   // lado izquierdo
    addFace(v, F, B, C, G, glm::vec3(1.0f, 0.0f, 0.0f), uv.right);   // lado derecho
    addFace(v, E, A, B, F, glm::vec3(0.0f, -1.0f, 0.0f), uv.bottom); // cuello/parte inferior
    addFace(v, H, G, C, D, glm::vec3(0.0f, 1.0f, 0.0f), uv.top);     // arriba
    return v;
}

void setupMesh(unsigned int& VAO, unsigned int& VBO, const std::vector<float>& vertices)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Normal attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // Texture attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    
    glBindVertexArray(0);
}

void drawVAO(Shader& shader, unsigned int VAO, int vertexCount, unsigned int diffuseTex, unsigned int specularTex, glm::vec3 position, glm::vec3 scale, float rotationY, glm::vec3 tint, float specStrength)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, scale);
    shader.setMat4("model", model);
    shader.setVec3("tintColor", tint);
    shader.setFloat("specularStrength", specStrength);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, diffuseTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, specularTex);
    
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
}

HeadUV fryUV()
{
    const float W = 1320.0f, H = 1020.0f;
    return {
        px(723, 337, 963, 504, W, H),   // FRONT: cara Fry
        px(243, 337, 483, 504, W, H),   // BACK: posterior de cabeza
        px(483, 337, 723, 504, W, H),   // LEFT: oreja izquierda
        px(963, 337, 1203, 504, W, H),  // RIGHT: oreja derecha
        px(723, 504, 963, 744, W, H),   // BOTTOM: cuello
        px(723, 98, 963, 337, W, H)     // TOP: cabello arriba
    };
}

HeadUV homerUV()
{
    const float W = 1023.0f, H = 810.0f;
    return {
        px(566, 258, 775, 400, W, H),   // FRONT: cara Homer
        px(149, 258, 358, 400, W, H),   // BACK: posterior
        px(358, 258, 566, 400, W, H),   // LEFT: oreja izquierda
        px(775, 258, 983, 400, W, H),   // RIGHT: oreja derecha
        px(566, 400, 775, 610, W, H),   // BOTTOM
        px(566, 47, 775, 258, W, H)     // TOP
    };
}

HeadUV floorUV()
{
    const float W = 555.0f, H = 395.0f;
    return {
        px(165, 134, 293, 262, W, H),  // FRONT
        px(421, 134, 549, 262, W, H),  // BACK
        px(37, 134, 165, 262, W, H),   // LEFT
        px(293, 134, 421, 262, W, H),  // RIGHT
        px(165, 262, 293, 390, W, H),  // BOTTOM
        px(165, 6, 293, 134, W, H)     // TOP
    };
}

HeadUV containerUV()
{
    // Para el contenedor de madera clasico mapearemos todo el cubo a una textura cuadrada entera (0,0 a 1,1)
    UVRect full = { 0.0f, 0.0f, 1.0f, 1.0f };
    return { full, full, full, full, full, full };
}

int main()
{
    std::cout << "Tarea B2T4 - Phong con Diffuse y Specular Map - Bryan Steeven Ayala Pabon\n";
    std::cout << "Controles: WASD para mover, mouse para mirar, SPACE/SHIFT para altura, ESC para salir.\n";

    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Tarea B2T4 - Iluminacion Phong con Diffuse/Specular Maps", NULL, NULL);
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

    // Cargar shaders de B2T4
    Shader lightingShader("shaders/shader_b2t4_phong.vs", "shaders/shader_b2t4_phong.fs");
    Shader lightCubeShader("shaders/shader_b2t4_lightcube.vs", "shaders/shader_b2t4_lightcube.fs");

    // Configurar samplers
    lightingShader.use();
    lightingShader.setInt("material.diffuse", 0);
    lightingShader.setInt("material.specular", 1);

    // Generar mallas con posiciones y normales
    unsigned int floorVAO, floorVBO, fryVAO, fryVBO, homerVAO, homerVBO, containerVAO, containerVBO, lightCubeVAO, lightCubeVBO;
    
    std::vector<float> floorMesh = buildHeadCube(floorUV());
    setupMesh(floorVAO, floorVBO, floorMesh);
    
    std::vector<float> fryMesh = buildHeadCube(fryUV());
    setupMesh(fryVAO, fryVBO, fryMesh);
    
    std::vector<float> homerMesh = buildHeadCube(homerUV());
    setupMesh(homerVAO, homerVBO, homerMesh);

    std::vector<float> containerMesh = buildHeadCube(containerUV());
    setupMesh(containerVAO, containerVBO, containerMesh);
    
    // La malla del cubo de luz simplemente usa el mismo layout del VAO
    setupMesh(lightCubeVAO, lightCubeVBO, containerMesh);

    // Cargar texturas
    unsigned int floorTexture = loadTexture("textures/b2t3_floor_custom_papercraft_clean.png");
    unsigned int fryTexture = loadTexture("textures/b2t3_model_fry_texture3.png");
    unsigned int homerTexture = loadTexture("textures/b2t3_model_homer_texture7.png");
    unsigned int containerTexture = loadTexture("textures/container2.png");
    unsigned int containerSpecular = loadTexture("textures/container2_specular.png");
    
    // Textura solida para especular uniforme (brillo mate de madera/piel)
    unsigned int solidGreySpecular = loadSolidTexture(80, 80, 80);

    // Crear bloques del piso
    std::vector<glm::vec3> floorBlocks;
    for (int z = -8; z <= 8; ++z)
        for (int x = -8; x <= 8; ++x)
            floorBlocks.push_back(glm::vec3((float)x, -0.55f, (float)z));

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime(); deltaTime = currentFrame - lastFrame; lastFrame = currentFrame;
        processInput(window);

        // Color del fondo (atardecer oscuro)
        glClearColor(0.08f, 0.08f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 1. Calcular posicion de la luz movil
        float t = currentFrame;
        glm::vec3 lightPos(4.5f * std::sin(t * 0.75f), 3.2f + 1.0f * std::sin(t * 1.5f), 4.5f * std::cos(t * 0.75f));
        glm::vec3 lightColor(1.0f, 0.95f, 0.85f); // Luz calida

        // 2. Dibujar objetos iluminados
        lightingShader.use();
        int fbWidth, fbHeight; glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        float aspect = fbHeight > 0 ? (float)fbWidth / (float)fbHeight : (float)SCR_WIDTH / (float)SCR_HEIGHT;
        lightingShader.setMat4("projection", glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f));
        lightingShader.setMat4("view", camera.GetViewMatrix());
        lightingShader.setVec3("viewPos", camera.Position);

        // Propiedades de la luz
        lightingShader.setVec3("light.position", lightPos);
        lightingShader.setVec3("light.ambient", 0.15f, 0.15f, 0.2f); // Luz ambiental azulada de noche
        lightingShader.setVec3("light.diffuse", lightColor * 0.85f);
        lightingShader.setVec3("light.specular", 1.0f, 1.0f, 1.0f);

        // Propiedades de material base
        lightingShader.setFloat("material.shininess", 32.0f);

        // Dibujar el piso (Phong con mapa difuso de madera/cesped y mapa especular mate uniforme)
        for (const glm::vec3& p : floorBlocks)
        {
            drawVAO(lightingShader, floorVAO, 36, floorTexture, solidGreySpecular, p, glm::vec3(1.0f), 0.0f, glm::vec3(1.0f), 0.3f);
        }

        // Dibujar la cabeza de Fry flotando (de la tarea anterior)
        glm::vec3 fryPos(-2.2f + std::sin(t * 1.00f) * 0.8f, 1.0f + 0.15f * std::abs(std::sin(t * 2.2f)), -0.5f + std::cos(t * 0.8f) * 0.45f);
        drawVAO(lightingShader, fryVAO, 36, fryTexture, solidGreySpecular,
            fryPos, glm::vec3(1.3f), 12.0f * std::sin(t * 1.4f), glm::vec3(1.0f), 0.4f);

        // Dibujar la cabeza de Homer flotando (de la tarea anterior)
        glm::vec3 homerPos(2.2f + std::cos(t * 0.95f) * 0.8f, 1.0f + 0.15f * std::abs(std::cos(t * 2.0f)), -0.5f + std::sin(t * 0.85f) * 0.45f);
        drawVAO(lightingShader, homerVAO, 36, homerTexture, solidGreySpecular,
            homerPos, glm::vec3(1.3f), 180.0f + 14.0f * std::sin(t * 1.3f), glm::vec3(1.0f), 0.4f);

        // Dibujar 4 Contenedores en las esquinas (diffuse + specular map metalico real)
        // Apartados del centro para no atravesar las caras flotantes, girando para lucir el brillo especular.
        glm::vec3 corners[4] = {
            glm::vec3(-6.0f, 0.75f, -6.0f),
            glm::vec3( 6.0f, 0.75f, -6.0f),
            glm::vec3(-6.0f, 0.75f,  6.0f),
            glm::vec3( 6.0f, 0.75f,  6.0f)
        };
        for (int i = 0; i < 4; ++i)
        {
            drawVAO(lightingShader, containerVAO, 36, containerTexture, containerSpecular,
                corners[i], glm::vec3(1.5f), t * 25.0f + i * 90.0f, glm::vec3(1.0f), 1.0f);
        }

        // Dibujar versiones pequenias persiguiendose
        glm::vec3 chaseCenter(0.0f, 0.5f, 2.8f);
        glm::vec3 frySmallPos = chaseCenter + glm::vec3(std::cos(t * 1.35f) * 1.5f, 0.0f, std::sin(t * 1.35f) * 1.1f);
        glm::vec3 homerSmallPos = chaseCenter + glm::vec3(std::cos(t * 1.35f + 3.14f) * 1.5f, 0.0f, std::sin(t * 1.35f + 3.14f) * 1.1f);
        
        drawVAO(lightingShader, fryVAO, 36, fryTexture, solidGreySpecular,
            glm::vec3(frySmallPos.x, 0.65f + 0.08f * std::abs(std::sin(t * 3.0f)), frySmallPos.z),
            glm::vec3(0.8f), -t * 77.0f, glm::vec3(1.0f), 0.3f);
            
        drawVAO(lightingShader, homerVAO, 36, homerTexture, solidGreySpecular,
            glm::vec3(homerSmallPos.x, 0.65f + 0.08f * std::abs(std::cos(t * 3.0f)), homerSmallPos.z),
            glm::vec3(0.8f), -t * 77.0f + 180.0f, glm::vec3(1.0f), 0.3f);

        // 3. Dibujar cubo de la fuente de luz
        lightCubeShader.use();
        lightCubeShader.setMat4("projection", glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f));
        lightCubeShader.setMat4("view", camera.GetViewMatrix());
        
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, lightPos);
        model = glm::scale(model, glm::vec3(0.4f)); // Cubo pequeno (foco)
        lightCubeShader.setMat4("model", model);
        lightCubeShader.setVec3("lampColor", lightColor);
        
        glBindVertexArray(lightCubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &floorVAO); glDeleteVertexArrays(1, &fryVAO); glDeleteVertexArrays(1, &homerVAO); glDeleteVertexArrays(1, &containerVAO); glDeleteVertexArrays(1, &lightCubeVAO);
    glDeleteBuffers(1, &floorVBO); glDeleteBuffers(1, &fryVBO); glDeleteBuffers(1, &homerVBO); glDeleteBuffers(1, &containerVBO); glDeleteBuffers(1, &lightCubeVBO);
    
    glfwTerminate();
    return 0;
}

unsigned int loadTexture(const char* path, bool repeat)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(false); // atlas UVs de B2T3 asumen sin flip vertical
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrChannels == 1) format = GL_RED;
        else if (nrChannels == 4) format = GL_RGBA;
        
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    }
    else
    {
        std::cout << "Failed to load texture: " << path << std::endl;
        const unsigned char fallback[] = {255, 0, 255, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback);
    }
    stbi_image_free(data);
    return textureID;
}

unsigned int loadSolidTexture(unsigned char r, unsigned char g, unsigned char b)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    unsigned char data[] = { r, g, b, 255 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    return textureID;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
        
    camera.MovementSpeed = 4.5f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.Position.y += camera.MovementSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        camera.Position.y -= camera.MovementSpeed * deltaTime;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = (float)xposIn, ypos = (float)yposIn;
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // invertido ya que y va de abajo hacia arriba
    lastX = xpos;
    lastY = ypos;
    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll((float)yoffset);
}
