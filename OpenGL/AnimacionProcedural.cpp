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
#include <string>

// Prototipos de funciones
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);
unsigned int loadTexture(const char* path, bool repeat = false);

// Constantes de ventana
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Camara
Camera camera(glm::vec3(0.0f, 6.0f, 15.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -20.0f);
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Delta Time
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Variables de control de animacion
int waveMode = 0;              // 0 = Serpenteo Horizontal, 1 = Ondulacion Vertical, 2 = Enroscamiento Helicoidal
int firePattern = 0;           // 0 = Normal, 1 = Pulsante (Rafagas), 2 = Helicoidal (Vortice), 3 = Dispersion Ancha
bool breatheFire = true;       // Activo por defecto
float animSpeed = 1.0f;        // Factor de velocidad global de animacion

// Estructuras para la simulacion
struct Segment {
    glm::vec3 position;
    glm::vec3 prevPosition;
    glm::vec3 direction;
};

struct Particle {
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 color;
    float life;
    float size;
};

// Vertices de un cubo con coordenadas de textura
float cubeVertices[] = {
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,

    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

    -0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  1.0f, 0.0f,

     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,

    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,

    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f, 1.0f
};

// Inicializacion de la malla
void setupCubeMesh(unsigned int& VAO, unsigned int& VBO) {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

// Dibujado de un cubo instanciado
void drawCubeInstance(Shader& shader, unsigned int VAO, unsigned int texture, glm::vec3 position, glm::vec3 scale, float yaw, float pitch, float roll, glm::vec3 tint) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, pitch, glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, roll, glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, scale);

    shader.setMat4("model", model);
    shader.setVec3("tintColor", tint);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

int main()
{
    // Creditos e informacion del grupo
    std::cout << "========================================================================\n";
    std::cout << "ESCUELA POLITECNICA NACIONAL\n";
    std::cout << "FACULTAD DE INGENIERIA DE SISTEMAS\n";
    std::cout << "COMPUTACION GRAFICA - PRACTICA B2P1 - GRUPO 7\n";
    std::cout << "========================================================================\n";
    std::cout << "Integrantes:\n";
    std::cout << "- Bryan Ayala\n";
    std::cout << "- Juan Chugá\n";
    std::cout << "- Ricardo Garzón\n";
    std::cout << "- Anayomi Quishpe\n";
    std::cout << "========================================================================\n\n";

    std::cout << "Controles:\n";
    std::cout << "- [1]: Cambiar Modo de Ondulacion (Horizontal, Vertical, Enroscamiento)\n";
    std::cout << "- [2]: Cambiar patron de fuego (Normal, Rafagas, Vortice, Dispersion)\n";
    std::cout << "- [TECLA ARRIBA / ABAJO]: Modificar velocidad de animacion\n";
    std::cout << "- [W, A, S, D]: Volar Camara\n";
    std::cout << "- [SPACE / SHIFT]: Elevar / Bajar Camara\n";
    std::cout << "- [ESC]: Cerrar aplicacion\n\n";

    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Grupo 7 - Animacion Procedural de Dragon en OpenGL", NULL, NULL);
    if (!window) {
        std::cout << "Error al crear la ventana GLFW" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Error al inicializar GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Cargar Shaders
    Shader shader("shaders/shader_b2t3_minecraft.vs", "shaders/shader_b2t3_minecraft.fs");
    shader.use();
    shader.setInt("texture1", 0);

    // Crear VAO/VBO del cubo
    unsigned int cubeVAO, cubeVBO;
    setupCubeMesh(cubeVAO, cubeVBO);

    // Cargar Texturas
    unsigned int waterTex = loadTexture("textures/b2t3_water.png", true);
    unsigned int scalesTex = loadTexture("textures/container2.png");
    unsigned int lavaTex = loadTexture("textures/b2t3_lava.png");
    unsigned int eyeTex = loadTexture("textures/b2t3_stone.png");
    unsigned int hornTex = loadTexture("textures/b2t3_floor_grass_block.png");

    // Configuracion de la cadena cinematica
    const int NUM_SEGMENTS = 25;
    std::vector<Segment> body(NUM_SEGMENTS);
    float segmentDist = 0.55f;

    for (int i = 0; i < NUM_SEGMENTS; ++i) {
        body[i].position = glm::vec3(0.0f, 4.0f, -static_cast<float>(i) * segmentDist);
        body[i].prevPosition = body[i].position;
        body[i].direction = glm::vec3(0.0f, 0.0f, 1.0f);
    }

    // Particulas
    std::vector<Particle> particles;
    const int MAX_PARTICLES = 150;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.53f, 0.72f, 0.98f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        shader.setBool("useFog", true);

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        float aspect = fbHeight > 0 ? (float)fbWidth / (float)fbHeight : (float)SCR_WIDTH / (float)SCR_HEIGHT;
        shader.setMat4("projection", glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f));
        shader.setMat4("view", camera.GetViewMatrix());

        // =====================================================================
        // FORMULA 1: SIMULACION DE OLEAJE DE AGUA PROCEDURAL
        // Ecuacion de interferencia de ondas en 2D:
        // y(x, z, t) = A * sin(kx * x + w * t) * cos(kz * z + w * t)
        // =====================================================================
        for (int z = -12; z <= 12; ++z) {
            for (int x = -12; x <= 12; ++x) {
                float timeFactor = currentFrame * 1.5f;
                float heightOffset = 0.25f * std::sin(static_cast<float>(x) * 0.4f + timeFactor) * 
                                     std::cos(static_cast<float>(z) * 0.4f + timeFactor);
                glm::vec3 waterBlockPos(static_cast<float>(x), heightOffset, static_cast<float>(z));
                drawCubeInstance(shader, cubeVAO, waterTex, waterBlockPos, glm::vec3(1.0f, 0.6f, 1.0f), 0.0f, 0.0f, 0.0f, glm::vec3(0.5f, 0.8f, 1.0f));
            }
        }

        // =====================================================================
        // FORMULA 2: TRAYECTORIA PROCEDURAL EN 3D DE LA CABEZA (Lissajous)
        // Curva parametrica tridimensional en 8:
        // x(t) = Ax * sin(wx * t)
        // y(t) = By + Ay * sin(wy * t)
        // z(t) = Az * cos(wz * t)
        // =====================================================================
        float t = currentFrame * animSpeed;
        glm::vec3 targetPos;

        if (waveMode == 2) {
            // Espiral helicoidal
            targetPos = glm::vec3(
                std::cos(t * 0.8f) * 4.0f,
                3.0f + std::sin(t * 1.5f) * 1.5f,
                std::sin(t * 0.8f) * 4.0f
            );
        } else {
            // Lissajous 3D
            targetPos = glm::vec3(
                std::sin(t * 0.5f) * 9.0f,
                3.5f + std::sin(t * 1.1f) * 2.0f,
                std::cos(t * 0.25f) * 9.0f
            );
        }

        body[0].prevPosition = body[0].position;
        body[0].position = targetPos;

        // =====================================================================
        // FORMULA 3: CADENA CINEMATICA (RESTRICCION DE DISTANCIA FIJA)
        // Cada nodo i sigue al nodo i-1 manteniendo una distancia constante 'd':
        // p_i = p_{i-1} - (u_dir * d)
        // donde u_dir es el vector de direccion normalizado entre p_i y p_{i-1}.
        // =====================================================================
        for (int i = 1; i < NUM_SEGMENTS; ++i) {
            body[i].prevPosition = body[i].position;
            glm::vec3 toParent = body[i - 1].position - body[i].position;
            float currentDist = glm::length(toParent);

            if (currentDist > 0.001f) {
                body[i].position = body[i - 1].position - (toParent / currentDist) * segmentDist;
                body[i].direction = glm::normalize(toParent);
            }
        }

        // 4. Dibujado de los segmentos del dragon
        for (int i = 0; i < NUM_SEGMENTS; ++i) {
            // =================================================================
            // FORMULA 4: ADELGAZAMIENTO UNIFORME (TAPERING PROCEDURAL)
            // Escala decreciente de los segmentos desde la cabeza hasta la cola:
            // scale_i = 1.0 - (i / N) * 0.75
            // =================================================================
            float scaleMultiplier = 1.0f - (static_cast<float>(i) / static_cast<float>(NUM_SEGMENTS)) * 0.75f;
            glm::vec3 segmentScale(1.0f * scaleMultiplier);

            glm::vec3 dir = (i == 0) ? glm::normalize(body[0].position - body[0].prevPosition) : body[i].direction;
            if (glm::length(dir) < 0.001f) dir = glm::vec3(0.0f, 0.0f, 1.0f);

            // =================================================================
            // FORMULA 5: ALINEACION DE ORIENTACION EN BASE A VELOCIDAD
            // Calculo de los angulos locales yaw (giro) y pitch (inclinacion):
            // yaw = atan2(dir_x, dir_z)
            // pitch = -asin(dir_y)
            // =================================================================
            float yaw = std::atan2(dir.x, dir.z);
            float pitch = -std::asin(dir.y);
            float roll = 0.0f;

            glm::vec3 renderPos = body[i].position;
            glm::vec3 right = glm::normalize(glm::cross(dir, glm::vec3(0.0f, 1.0f, 0.0f)));
            if (glm::isnan(right.x) || glm::isnan(right.y) || glm::isnan(right.z)) right = glm::vec3(1.0f, 0.0f, 0.0f);

            // =================================================================
            // FORMULA 6: PROPAGACION DE ONDAS SECUNDARIAS
            // Desplazamiento ondulante sinusoidal del cuerpo:
            // wave_i = sin(w_wave * t - i * phi) * A_wave
            // =================================================================
            float wave = std::sin(t * 6.0f - static_cast<float>(i) * 0.4f) * 0.28f * scaleMultiplier;

            if (waveMode == 0) {
                renderPos += right * wave;
                yaw += wave * 0.3f;
            } else if (waveMode == 1) {
                renderPos.y += wave;
                pitch += wave * 0.3f;
            }

            glm::vec3 bodyTint = glm::vec3(0.0f, 0.75f - (static_cast<float>(i)/NUM_SEGMENTS)*0.35f, 0.45f + (static_cast<float>(i)/NUM_SEGMENTS)*0.35f);

            if (i == 0) {
                // Cabeza
                glm::mat4 headModel = glm::mat4(1.0f);
                headModel = glm::translate(headModel, renderPos);
                headModel = glm::rotate(headModel, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
                headModel = glm::rotate(headModel, pitch, glm::vec3(1.0f, 0.0f, 0.0f));
                headModel = glm::rotate(headModel, roll, glm::vec3(0.0f, 0.0f, 1.0f));
                
                glm::mat4 headRenderModel = glm::scale(headModel, segmentScale * 1.3f);
                shader.setMat4("model", headRenderModel);
                shader.setVec3("tintColor", glm::vec3(0.0f, 0.85f, 0.3f));
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, scalesTex);
                glBindVertexArray(cubeVAO);
                glDrawArrays(GL_TRIANGLES, 0, 36);

                // =============================================================
                // FORMULA 7: PARPADEO PROCEDURAL DE LOS OJOS
                // Factor de escala vertical en Y:
                // scale_Y = |sin(progress * pi + pi/2)| en el intervalo del parpadeo
                // =============================================================
                float blinkPeriod = 3.5f;
                float blinkDuration = 0.15f;
                float blinkTimer = std::fmod(currentFrame, blinkPeriod);
                float blinkScaleY = 1.0f;

                if (blinkTimer > (blinkPeriod - blinkDuration)) {
                    float progress = (blinkTimer - (blinkPeriod - blinkDuration)) / blinkDuration;
                    blinkScaleY = std::abs(std::sin(progress * 3.14159265f + 3.14159265f / 2.0f));
                    if (blinkScaleY < 0.05f) blinkScaleY = 0.05f;
                }

                // Ojos (Anclados jerarquicamente en la cara frontal)
                // Izquierdo
                glm::mat4 eyeModelL = headModel;
                eyeModelL = glm::translate(eyeModelL, glm::vec3(-0.3f, 0.2f, 0.655f)); 
                eyeModelL = glm::scale(eyeModelL, segmentScale * glm::vec3(0.22f, 0.22f * blinkScaleY, 0.08f));
                shader.setMat4("model", eyeModelL);
                shader.setVec3("tintColor", glm::vec3(1.0f, 0.0f, 0.0f));
                glBindTexture(GL_TEXTURE_2D, eyeTex);
                glDrawArrays(GL_TRIANGLES, 0, 36);

                // Derecho
                glm::mat4 eyeModelR = headModel;
                eyeModelR = glm::translate(eyeModelR, glm::vec3(0.3f, 0.2f, 0.655f));
                eyeModelR = glm::scale(eyeModelR, segmentScale * glm::vec3(0.22f, 0.22f * blinkScaleY, 0.08f));
                shader.setMat4("model", eyeModelR);
                shader.setVec3("tintColor", glm::vec3(1.0f, 0.0f, 0.0f));
                glDrawArrays(GL_TRIANGLES, 0, 36);

                // Cuernos (Anclados jerarquicamente)
                // Izquierdo
                glm::mat4 hornModelL = headModel;
                hornModelL = glm::translate(hornModelL, glm::vec3(-0.35f, 0.75f, -0.2f));
                hornModelL = glm::rotate(hornModelL, 0.3f, glm::vec3(1.0f, 0.0f, 0.0f));
                hornModelL = glm::rotate(hornModelL, -0.2f, glm::vec3(0.0f, 0.0f, 1.0f));
                hornModelL = glm::scale(hornModelL, segmentScale * glm::vec3(0.2f, 0.5f, 0.2f));
                shader.setMat4("model", hornModelL);
                shader.setVec3("tintColor", glm::vec3(0.9f, 0.4f, 0.1f));
                glBindTexture(GL_TEXTURE_2D, hornTex);
                glDrawArrays(GL_TRIANGLES, 0, 36);

                // Derecho
                glm::mat4 hornModelR = headModel;
                hornModelR = glm::translate(hornModelR, glm::vec3(0.35f, 0.75f, -0.2f));
                hornModelR = glm::rotate(hornModelR, 0.3f, glm::vec3(1.0f, 0.0f, 0.0f));
                hornModelR = glm::rotate(hornModelR, 0.2f, glm::vec3(0.0f, 0.0f, 1.0f));
                hornModelR = glm::scale(hornModelR, segmentScale * glm::vec3(0.2f, 0.5f, 0.2f));
                shader.setMat4("model", hornModelR);
                shader.setVec3("tintColor", glm::vec3(0.9f, 0.4f, 0.1f));
                glDrawArrays(GL_TRIANGLES, 0, 36);

            } else {
                // Segmento corporal
                drawCubeInstance(shader, cubeVAO, scalesTex, renderPos, segmentScale, yaw, pitch, roll, bodyTint);

                // Aleta dorsal
                glm::vec3 upVector = glm::normalize(glm::cross(right, dir));
                glm::vec3 finPos = renderPos + upVector * (segmentScale.y * 0.45f);
                drawCubeInstance(shader, cubeVAO, hornTex, finPos, segmentScale * glm::vec3(0.18f, 0.42f, 0.35f), yaw, pitch - 0.2f, roll, glm::vec3(0.85f, 0.1f, 0.2f));
            }

            // Aleta trasera de la cola
            if (i == NUM_SEGMENTS - 1) {
                glm::vec3 tailFinPos = renderPos - dir * 0.4f;
                drawCubeInstance(shader, cubeVAO, hornTex, tailFinPos, segmentScale * glm::vec3(0.1f, 1.2f, 0.8f), yaw, pitch, roll, glm::vec3(0.9f, 0.1f, 0.2f));
            }
        }

        // 5. Emision de particulas de fuego
        bool emitFireThisFrame = breatheFire;
        
        if (firePattern == 1) {
            emitFireThisFrame = (std::fmod(currentFrame, 0.6f) < 0.3f);
        }

        if (emitFireThisFrame && animSpeed > 0.01f) {
            glm::vec3 headDir = (body[0].position - body[0].prevPosition);
            if (glm::length(headDir) < 0.001f) headDir = glm::vec3(0.0f, 0.0f, 1.0f);
            headDir = glm::normalize(headDir);

            glm::vec3 rightVec = glm::normalize(glm::cross(headDir, glm::vec3(0.0f, 1.0f, 0.0f)));
            if (glm::isnan(rightVec.x) || glm::isnan(rightVec.y) || glm::isnan(rightVec.z)) rightVec = glm::vec3(1.0f, 0.0f, 0.0f);

            float waveVal = std::sin(t * 6.0f) * 0.28f;
            glm::vec3 headRenderPos = body[0].position;
            if (waveMode == 0) {
                headRenderPos += rightVec * waveVal;
            } else if (waveMode == 1) {
                headRenderPos.y += waveVal;
            }
            
            glm::vec3 mouthPos = headRenderPos + headDir * 0.8f;

            int particlesToEmit = 3;
            for (int k = 0; k < particlesToEmit; ++k) {
                if (particles.size() < MAX_PARTICLES) {
                    Particle p;
                    p.position = mouthPos;
                    float angle1 = static_cast<float>(rand() % 100) / 100.0f * 6.28f;
                    
                    float spread = 0.35f;
                    if (firePattern == 3) {
                        spread = 0.75f;
                    }

                    p.velocity = headDir * 4.0f + rightVec * std::sin(angle1) * spread + glm::vec3(0.0f, 1.2f, 0.0f) * std::cos(angle1) * spread;

                    // Vortice helicoidal (patron 2)
                    if (firePattern == 2) {
                        float theta = currentFrame * 22.0f + static_cast<float>(k) * 2.0f;
                        p.velocity += (rightVec * std::sin(theta) + glm::vec3(0.0f, 1.0f, 0.0f) * std::cos(theta)) * 1.8f;
                    }

                    p.color = glm::vec3(1.0f, 0.8f + (rand() % 20) / 100.0f, 0.0f);
                    p.life = 1.0f;
                    p.size = 0.15f + (rand() % 10) / 100.0f;
                    particles.push_back(p);
                }
            }
        }

        // Actualizar particulas
        for (auto it = particles.begin(); it != particles.end();) {
            it->position += it->velocity * deltaTime;
            it->velocity.y += 0.5f * deltaTime;
            it->life -= 1.5f * deltaTime;

            if (it->life > 0.6f) {
                it->color = glm::vec3(1.0f, 0.8f, 0.0f);
            } else if (it->life > 0.3f) {
                it->color = glm::vec3(0.9f, 0.45f, 0.05f);
            } else {
                it->color = glm::vec3(0.7f, 0.1f, 0.0f);
            }

            if (it->life <= 0.0f) {
                it = particles.erase(it);
            } else {
                drawCubeInstance(shader, cubeVAO, lavaTex, it->position, glm::vec3(it->size * it->life), 0.0f, 0.0f, 0.0f, it->color);
                ++it;
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &cubeVAO);
    glDeleteBuffers(1, &cubeVBO);
    glDeleteTextures(1, &waterTex);
    glDeleteTextures(1, &scalesTex);
    glDeleteTextures(1, &lavaTex);
    glDeleteTextures(1, &eyeTex);
    glDeleteTextures(1, &hornTex);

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
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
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
        std::cout << "Error al cargar textura: " << path << std::endl;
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

    camera.MovementSpeed = 5.5f;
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

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_1) {
            waveMode = (waveMode + 1) % 3;
            if (waveMode == 0) std::cout << "[INFO] Modo Onda: Serpenteo Horizontal\n";
            else if (waveMode == 1) std::cout << "[INFO] Modo Onda: Undulacion Vertical\n";
            else if (waveMode == 2) std::cout << "[INFO] Modo Onda: Enroscamiento Helicoidal\n";
        }
        if (key == GLFW_KEY_2) {
            firePattern = (firePattern + 1) % 4;
            if (firePattern == 0) std::cout << "[INFO] Patron Fuego: Lanzallamas Normal\n";
            else if (firePattern == 1) std::cout << "[INFO] Patron Fuego: Llama Pulsante (Rafagas)\n";
            else if (firePattern == 2) std::cout << "[INFO] Patron Fuego: Fuego Helicoidal (Vortice)\n";
            else if (firePattern == 3) std::cout << "[INFO] Patron Fuego: Llama de Dispersion Ancha\n";
        }
        if (key == GLFW_KEY_UP) {
            animSpeed += 0.25f;
            if (animSpeed > 3.0f) animSpeed = 3.0f;
            std::cout << "[INFO] Velocidad animacion: " << animSpeed << "x\n";
        }
        if (key == GLFW_KEY_DOWN) {
            animSpeed -= 0.25f;
            if (animSpeed < 0.0f) animSpeed = 0.0f;
            std::cout << "[INFO] Velocidad animacion: " << animSpeed << "x\n";
        }
    }
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}
