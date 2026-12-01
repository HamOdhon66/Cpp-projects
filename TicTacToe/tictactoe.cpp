#include <GLFW/glfw3.h>

int main()
{
    // Initialise GLFW
    if (!glfwInit())
        return -1;

    // Create window
    GLFWwindow* window = glfwCreateWindow(
        800, 600,
        "Hello GLFW",
        NULL, NULL
    );

    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    // Main loop
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
    }

    // Cleanup
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}