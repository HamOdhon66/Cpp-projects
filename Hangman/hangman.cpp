#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <cctype>
#include <vector>
#include <algorithm>
#include <sstream>
#include "stb_easy_font.h"
#include <cmath>

bool makeGuess(
    char guess,
    const std::string& secretWord,
    std::string& displayWord,
    std::vector<char>& guessedLetters,
    int& wrongGuesses)
{
    guess = static_cast<char>(
        std::tolower(static_cast<unsigned char>(guess)));

    if (!std::isalpha(static_cast<unsigned char>(guess)))
        return false;

    if (std::find(guessedLetters.begin(), guessedLetters.end(), guess)
        != guessedLetters.end())
        return false;

    guessedLetters.push_back(guess);

    bool found = false;

    for (std::size_t i = 0; i < secretWord.length(); i++)
    {
        if (secretWord[i] == guess)
        {
            displayWord[i] = guess;
            found = true;
        }
    }

    if (!found)
        wrongGuesses++;

    return true;
}

char latestGuess = '\0';

void keyPressed(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS && key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
    {
        latestGuess = static_cast<char>('a' + (key - GLFW_KEY_A));
    }
}

void drawLine(float x1, float y1, float x2, float y2)
{
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

void drawText(float x, float y, const char* text);

void drawWordSlots(const std::string& displayWord)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, 800.0, 600.0, 0.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glColor3f(0.9f, 0.9f, 0.9f);
    glLineWidth(3.0f);

    const float slotWidth = 40.0f;
    const float gap = 18.0f;
    const float totalWidth = displayWord.size() * (slotWidth + gap) - gap;
    const float startX = 430.0f;
    const float y = 370.0f;

    for (std::size_t i = 0; i < displayWord.size(); i++)
    {
        float x = startX + i * (slotWidth + gap);
        drawLine(x, y, x + slotWidth, y);
        if (displayWord[i] != '_')
{
            char letterText[2] = {displayWord[i], '\0'};
            drawText(x + 14.0f, y - 35.0f, letterText);
}
    }
}

void drawText(float x, float y, const char* text)
{
    char vertexBuffer[3000];

    int quads = stb_easy_font_print(
        x, y,
        const_cast<char*>(text),
        nullptr,
        vertexBuffer,
        sizeof(vertexBuffer));
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(3.0f, 3.0f, 1.0f);
    glTranslatef(-x, -y, 0.0f);

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, vertexBuffer);
    glDrawArrays(GL_QUADS, 0, quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
}

void drawHangman(int wrongGuesses)
{
    glColor3f(0.9f, 0.9f, 0.9f);
    glLineWidth(4.0f);

    // Gallows
    drawLine(30, 500, 160, 500);
    drawLine(80, 500, 60, 180);
    drawLine(80, 180, 260, 180);
    drawLine(280, 180, 260, 220);

    // Head
    if (wrongGuesses >= 1)
    {
        glBegin(GL_LINE_LOOP);
        for (int point = 0; point < 40; point++)
        {
            float angle = point * 6.28318f / 40;
            glVertex2f(350 + 30 * cosf(angle),
                       250 + 30 * sinf(angle));
        }
        glEnd();
    }

    // Body
    if (wrongGuesses >= 2)
        drawLine(350, 280, 350, 370);

    // Arms
    if (wrongGuesses >= 3)
        drawLine(350, 305, 310, 340);

    if (wrongGuesses >= 4)
        drawLine(350, 305, 390, 340);

    // Legs
    if (wrongGuesses >= 5)
        drawLine(350, 370, 315, 420);

    if (wrongGuesses >= 6)
        drawLine(350, 370, 385, 420);
}

int main()
{
    std::string secretWord;

    std::cout << "Player 1, enter the secret word: ";
    std::cin >> secretWord;

    for (char& letter : secretWord)
    {
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    }

    std::string displayWord(secretWord.length(), '_');
    std::vector<char> guessedLetters;
    int wrongGuesses = 0;
    const int maxWrongGuesses = 6;

        if (!glfwInit())
        return 1;

    GLFWwindow* window = glfwCreateWindow(
        800, 600, "Hangman", nullptr, nullptr);

    if (!window)
    {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, keyPressed);

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        if (latestGuess != '\0' &&
            displayWord != secretWord &&
            wrongGuesses < maxWrongGuesses)
        {
            makeGuess(
                latestGuess,
                secretWord,
                displayWord,
                guessedLetters,
                wrongGuesses);

            latestGuess = '\0';
        }
        std::ostringstream title;
        title << "Hangman | Word: ";

        for (char letter : displayWord)
        {
            title << letter << ' ';
        }

        title << "| Wrong guesses: " << wrongGuesses << "/" << maxWrongGuesses;
        glfwSetWindowTitle(window, title.str().c_str());

        glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        drawWordSlots(displayWord);
        drawHangman(wrongGuesses);

        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;


}