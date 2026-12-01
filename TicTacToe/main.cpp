#include <GLFW/glfw3.h>
#include <cmath>


char currentPlayer = 'X';

char board[9] = {
    ' ', ' ', ' ',
    ' ', ' ', ' ',
    ' ', ' ', ' '
};
bool hasWinner();

bool isDraw()
{
    for (int i = 0; i < 9; i++)
    {
        if (board[i] == ' ')
            return false;
    }

    return !hasWinner();
}

bool makeMove(int cell)
{
    if (cell < 0 || cell >= 9)
        return false;

    if (board[cell] != ' ' || hasWinner() || isDraw())
        return false;

    board[cell] = currentPlayer;

    if (!hasWinner() && !isDraw())
    {
        if (currentPlayer == 'X')
            currentPlayer = 'O';
        else
            currentPlayer = 'X';
    }

    return true;
}


bool hasWinner()
{
    const int wins[8][3] = {
        {0, 1, 2}, {3, 4, 5}, {6, 7, 8},
        {0, 3, 6}, {1, 4, 7}, {2, 5, 8},
        {0, 4, 8}, {2, 4, 6}
    };

    for (int i = 0; i < 8; i++)
    {
        int a = wins[i][0];
        int b = wins[i][1];
        int c = wins[i][2];

        if (board[a] != ' ' &&
            board[a] == board[b] &&
            board[b] == board[c])
        {
            return true;
        }
    }

    return false;
}

void mouseClick(GLFWwindow* window, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS)
        return;

    double mouseX;
    double mouseY;
    glfwGetCursorPos(window, &mouseX, &mouseY);

    int windowWidth;
    int windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);

    // Use a centered 3x3 board that is 450 by 450 pixels.
    double left = (windowWidth - 450) / 2.0;
    double top = (windowHeight - 450) / 2.0;

    if (mouseX < left || mouseX >= left + 450 ||
        mouseY < top || mouseY >= top + 450)
        return;

    int column = static_cast<int>((mouseX - left) / 150);
    int row = static_cast<int>((mouseY - top) / 150);
    int cell = row * 3 + column;

    makeMove(cell);
}

void drawLine(float x1, float y1, float x2, float y2)
{
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

void drawBoard()
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, 800.0, 600.0, 0.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Board bounds
    const float left = 175.0f;
    const float top = 75.0f;
    const float cellSize = 150.0f;

    glColor3f(0.9f, 0.9f, 0.9f);
    glLineWidth(4.0f);

    // Grid lines
    drawLine(left + cellSize, top, left + cellSize, top + 450);
    drawLine(left + 2 * cellSize, top, left + 2 * cellSize, top + 450);
    drawLine(left, top + cellSize, left + 450, top + cellSize);
    drawLine(left, top + 2 * cellSize, left + 450, top + 2 * cellSize);

    // Draw marks
    for (int cell = 0; cell < 9; cell++)
    {
        float centerX = left + (cell % 3) * cellSize + cellSize / 2;
        float centerY = top + (cell / 3) * cellSize + cellSize / 2;
        float size = 45.0f;

        if (board[cell] == 'X')
        {
            glColor3f(0.3f, 0.8f, 1.0f);
            drawLine(centerX - size, centerY - size, centerX + size, centerY + size);
            drawLine(centerX + size, centerY - size, centerX - size, centerY + size);
        }
        else if (board[cell] == 'O')
        {
            glColor3f(1.0f, 0.55f, 0.35f);

            glBegin(GL_LINE_LOOP);
            for (int point = 0; point < 40; point++)
            {
                float angle = point * 6.28318f / 40;
                glVertex2f(centerX + size * cosf(angle),
                           centerY + size * sinf(angle));
            }
            glEnd();
        }
    }
}

int main()
{
    if (!glfwInit())
        return 1;

    GLFWwindow* window = glfwCreateWindow(800, 600, "Tic-Tac-Toe", nullptr, nullptr);

    if (!window)
    {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    glfwSetMouseButtonCallback(window, mouseClick);

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        drawBoard();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}