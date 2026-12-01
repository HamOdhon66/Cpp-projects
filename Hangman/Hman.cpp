#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

int main()
{
    std::string secretWord;
    std::cout << "Player 1, enter the secret word: ";
    std::cin >> secretWord;

    for (char& letter : secretWord)
        letter = static_cast<char>(
            std::tolower(static_cast<unsigned char>(letter)));

    std::string displayWord(secretWord.length(), '_');
    std::vector<char> guessedLetters;
    int wrongGuesses = 0;

    while (displayWord != secretWord && wrongGuesses < 6)
    {
        std::cout << "\nWord: " << displayWord
                  << "\nWrong guesses: " << wrongGuesses << "/6\n"
                  << "Guess a letter: ";

        char guess;
        std::cin >> guess;
        guess = static_cast<char>(
            std::tolower(static_cast<unsigned char>(guess)));

        if (!std::isalpha(static_cast<unsigned char>(guess)) ||
            std::find(guessedLetters.begin(), guessedLetters.end(), guess)
                != guessedLetters.end())
        {
            std::cout << "Enter a new letter from A to Z.\n";
            continue;
        }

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
        {
            wrongGuesses++;

            if (wrongGuesses == 1) std::cout << "Head drawn!\n";
            else if (wrongGuesses == 2) std::cout << "Body drawn!\n";
            else if (wrongGuesses == 3) std::cout << "Left arm drawn!\n";
            else if (wrongGuesses == 4) std::cout << "Right arm drawn!\n";
            else if (wrongGuesses == 5) std::cout << "Left leg drawn!\n";
            else if (wrongGuesses == 6) std::cout << "Right leg drawn!\n";
        }
        else
        {
            std::cout << "Correct!\n";
        }
    }

    if (displayWord == secretWord)
        std::cout << "\nYou guessed the word: " << secretWord << "\n";
    else
        std::cout << "\nGame over. The word was: " << secretWord << "\n";

    return 0;
}