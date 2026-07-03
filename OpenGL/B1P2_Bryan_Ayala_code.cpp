#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <learnopengl/shader_s.h>

#include <iostream>
#include <cmath>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);

// Dimensiones de la ventana (cuadrada)
const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 1000;

// Control de movimiento
bool autoMode = true;
float manualOffset = 0.0f;
float lastTime = 0.0f;
bool spacePressedLast = false;

int main()
{
    // Presentacion en Consola
    std::cout << "Practica B1P2 - Bryan Ayala (0402059521)\n";
    std::cout << "Figura: Perro de Tangram (Imagen 36)\n";
    std::cout << "Controles: [ESPACIO] Cambiar modo | [A/D o Flechas] Mover manual | [ESC] Salir\n\n";

    // Inicializar GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Crear ventana de GLFW
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "B1P2 - Bryan Steeven Ayala Pabon - 0402059521", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    // Centrar la ventana en la pantalla
    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    if (primaryMonitor != NULL)
    {
        const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);
        if (mode != NULL)
        {
            int xPos = (mode->width - SCR_WIDTH) / 2;
            int yPos = (mode->height - SCR_HEIGHT) / 2;
            glfwSetWindowPos(window, xPos, yPos);
        }
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Inicializar GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    Shader ourShader("b1p2_vertex.vs", "b1p2_fragment.fs");

    // Coordenadas de los 9 triangulos (6 valores por vertice: x, y, z, r, g, b)
    float vertices[] = {
        // Triangulo grande A (G, H, I)
         -0.8828067577869f,  0.4599085517077f, 0.0f,   0.95f, 0.75f, 0.20f,
         -0.2842956833411f,  0.4598783843150f, 0.0f,   0.95f, 0.75f, 0.20f,
         -0.2840714571707f, -0.1393690759990f, 0.0f,   0.95f, 0.75f, 0.20f,

        // Triangulo grande B (P, Q, R)
         -0.2310734458562f,  0.1962719329387f, 0.0f,   0.35f, 0.75f, 0.45f,
          0.3814704752550f,  0.1960786885105f, 0.0f,   0.35f, 0.75f, 0.45f,
          0.3798391677799f, -0.4137413943852f, 0.0f,   0.35f, 0.75f, 0.45f,

        // Triangulo mediano (J, K, L)
         -0.2839120841501f,  0.2485053164476f, 0.0f,   0.60f, 0.80f, 0.25f,
          0.1371311308663f, -0.1713326036327f, 0.0f,   0.60f, 0.80f, 0.25f,
         -0.2840544855538f, -0.1712748921075f, 0.0f,   0.60f, 0.80f, 0.25f,

        // Triangulo pequeno A (M, N, O)
         -0.3793670203511f, -0.1713706366934f, 0.0f,   0.30f, 0.55f, 0.90f,
         -0.0695584810984f, -0.1718351846244f, 0.0f,   0.30f, 0.55f, 0.90f,
         -0.3795709623708f, -0.4829744867909f, 0.0f,   0.30f, 0.55f, 0.90f,

        // Triangulo pequeno B (S, R, T)
         -0.0617125898958f, -0.4135340844388f, 0.0f,   0.90f, 0.55f, 0.25f,
          0.3798391677799f, -0.4137413943852f, 0.0f,   0.90f, 0.55f, 0.25f,
          0.1590651864548f, -0.1936112197482f, 0.0f,   0.90f, 0.55f, 0.25f,

        // Cabeza (Cuadrado dividido en 2 triangulos)
         -0.9660000000000f,  0.1200000000000f, 0.0f,   0.90f, 0.35f, 0.35f,
         -0.7560000000000f,  0.3320000000000f, 0.0f,   0.90f, 0.35f, 0.35f,
         -0.5391318275819f,  0.1148021462078f, 0.0f,   0.90f, 0.35f, 0.35f,

         -0.9660000000000f,  0.1200000000000f, 0.0f,   0.90f, 0.35f, 0.35f,
         -0.5391318275819f,  0.1148021462078f, 0.0f,   0.90f, 0.35f, 0.35f,
         -0.7500150173754f, -0.0970786637247f, 0.0f,   0.90f, 0.35f, 0.35f,

        // Cola (Paralelogramo dividido en 2 triangulos)
          0.3814704752550f,  0.1960786885105f, 0.0f,   0.40f, 0.40f, 0.75f,
          0.7859972306459f,  0.0606305447010f, 0.0f,   0.40f, 0.40f, 0.75f,
          0.5117865021522f, -0.0866977553173f, 0.0f,   0.40f, 0.40f, 0.75f,

          0.5117865021522f, -0.0866977553173f, 0.0f,   0.40f, 0.40f, 0.75f,
          0.7859972306459f,  0.0606305447010f, 0.0f,   0.40f, 0.40f, 0.75f,
          0.9238407708505f, -0.2228829241728f, 0.0f,   0.40f, 0.40f, 0.75f
    };

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Atributo 0: Posición (x, y, z)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Atributo 1: Color (r, g, b)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    lastTime = (float)glfwGetTime();

    // Bucle de renderizado
    while (!glfwWindowShouldClose(window))
    {
        // Entrada de teclado
        processInput(window);

        // Fondo gris oscuro
        glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ourShader.use();

        // Calcular el desplazamiento diagonal
        float tx = 0.0f;
        float ty = 0.0f;

        if (autoMode)
        {
            // Movimiento senoidal diagonal (y = -x)
            float time = (float)glfwGetTime();
            float d = 0.25f * std::sin(time * 1.2f);
            tx = d;
            ty = -d;
        }
        else
        {
            // Movimiento manual
            tx = manualOffset;
            ty = -manualOffset;
        }

        // Pasar offset al vertex shader
        glUniform2f(glGetUniformLocation(ourShader.ID, "uOffset"), tx, ty);

        // Dibujar
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 27);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window)
{
    float currentTime = (float)glfwGetTime();
    float deltaTime = currentTime - lastTime;
    lastTime = currentTime;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Cambiar de modo con Espacio
    bool spacePressed = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spacePressed && !spacePressedLast)
    {
        autoMode = !autoMode;
        if (autoMode)
        {
            std::cout << "Modo automatico activo" << std::endl;
        }
        else
        {
            std::cout << "Modo manual activo. Mueve al perro con A/D o Flechas." << std::endl;
            // Evitar saltos bruscos al cambiar a manual
            float d = 0.25f * std::sin(currentTime * 1.2f);
            manualOffset = d;
        }
    }
    spacePressedLast = spacePressed;
 
    if (!autoMode)
    {
        const float speed = 0.5f;
        
        // Mover arriba-izquierda
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        {
            manualOffset -= speed * deltaTime;
            if (manualOffset < -0.25f) manualOffset = -0.25f; // Limite de pantalla
        }
        // Mover abajo-derecha
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        {
            manualOffset += speed * deltaTime;
            if (manualOffset > 0.25f) manualOffset = 0.25f; // Limite de pantalla
        }
    }
}

// Mantener relacion de aspecto cuadrada
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    int side = (width < height) ? width : height;
    glViewport((width - side) / 2, (height - side) / 2, side, side);
}
