#include <GLFW/glfw3.h> 

int main(void)
{
	GLFWwindow* window; // Creación de una variable que apunta a una ventana de GLFW

    /* Initialize the library */
	if (!glfwInit()) // Inicia la biblioteca GLFW, si falla detiene el programa y devuelve -1
		return -1; 

    /* Create a windowed mode window and its OpenGL context */
    window = glfwCreateWindow(940, 780, "Hola, soy Bryan Ayala", NULL, NULL); // Creación de una ventana con resolución y titulo personalizados
    if (!window) // Si la ventana falla al iniciarse, el programa termina con error
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
	glfwMakeContextCurrent(window); // Determina la ventana en la que se trabajará con OpenGL

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window)) // Mientras la ventana no sea cerrada
    {
        /* Render here */
        glClear(GL_COLOR_BUFFER_BIT); // Limpia el buffer de color de la ventana

        /* Swap front and back buffers */
		glfwSwapBuffers(window); // Intercambia entre el back buffer y el front buffer, mostrando lo que se ha renderizado en la ventana

        /* Poll for and process events */
        glfwPollEvents(); // Recopila los eventos del sistema
    }

	glfwTerminate(); // Se termina la ejecución de la biblioteca GLFW
    return 0;
}