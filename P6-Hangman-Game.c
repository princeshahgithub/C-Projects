/*
 * P6 - Hangman Game
 *
 * Concepts introduced:
 *   - Strings and character arrays (the secret word, guessed letters)
 *   - Random word selection with rand() / srand() and time()
 *   - 2D arrays of strings (word categories)
 *   - Character handling with ctype.h (tolower, isalpha)
 *   - Game state: revealed letters, wrong guesses, win/lose checks
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_WRONG 6
#define CATEGORY_COUNT 4
#define WORDS_PER_CATEGORY 8

static const char *categories[CATEGORY_COUNT] = {
    "Animals", "Fruits", "Programming", "Countries"
};

static const char *words[CATEGORY_COUNT][WORDS_PER_CATEGORY] = {
    {"elephant", "giraffe", "penguin", "dolphin",
     "kangaroo", "octopus", "cheetah", "buffalo"},
    {"mango", "banana", "orange", "papaya",
     "grapes", "peach", "melon", "cherry"},
    {"compiler", "function", "variable", "pointer",
     "array", "loop", "string", "struct"},
    {"india", "japan", "brazil", "canada",
     "egypt", "france", "nepal", "italy"}
};

/* One drawing per wrong guess, from 0 (empty gallows) to MAX_WRONG. */
static const char *hangman_stages[MAX_WRONG + 1] = {
    "  +---+\n"
    "  |   |\n"
    "      |\n"
    "      |\n"
    "      |\n"
    "      |\n"
    "=========\n",
    "  +---+\n"
    "  |   |\n"
    "  O   |\n"
    "      |\n"
    "      |\n"
    "      |\n"
    "=========\n",
    "  +---+\n"
    "  |   |\n"
    "  O   |\n"
    "  |   |\n"
    "      |\n"
    "      |\n"
    "=========\n",
    "  +---+\n"
    "  |   |\n"
    "  O   |\n"
    " /|   |\n"
    "      |\n"
    "      |\n"
    "=========\n",
    "  +---+\n"
    "  |   |\n"
    "  O   |\n"
    " /|\\  |\n"
    "      |\n"
    "      |\n"
    "=========\n",
    "  +---+\n"
    "  |   |\n"
    "  O   |\n"
    " /|\\  |\n"
    " /    |\n"
    "      |\n"
    "=========\n",
    "  +---+\n"
    "  |   |\n"
    "  O   |\n"
    " /|\\  |\n"
    " / \\  |\n"
    "      |\n"
    "=========\n"
};

/* Discard the rest of the current input line. */
static void clear_input_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Keep discarding until the end of the line. */
    }
}

/* Read an int, re-prompting on invalid input. Returns 0 on EOF. */
static int read_int(const char *prompt, int *value) {
    for (;;) {
        printf("%s", prompt);
        int result = scanf("%d", value);
        if (result == 1) {
            return 1;
        }
        if (result == EOF) {
            return 0;
        }
        printf("Invalid input. Please enter a number.\n");
        clear_input_line();
    }
}

/* Read a y/n confirmation. Returns 1 only for 'y' or 'Y'. */
static int read_confirmation(const char *prompt) {
    char confirm;
    printf("%s", prompt);
    if (scanf(" %c", &confirm) != 1) {
        return 0;
    }
    return confirm == 'y' || confirm == 'Y';
}

/* Print the word with unguessed letters hidden as underscores. */
static void display_word(const char *word, const int guessed[26]) {
    printf("Word: ");
    for (int i = 0; word[i] != '\0'; i++) {
        if (guessed[word[i] - 'a']) {
            printf("%c ", word[i]);
        } else {
            printf("_ ");
        }
    }
    printf("\n");
}

static void display_used_letters(const int guessed[26]) {
    printf("Used letters: ");
    int any = 0;
    for (int i = 0; i < 26; i++) {
        if (guessed[i]) {
            printf("%c ", 'a' + i);
            any = 1;
        }
    }
    if (!any) {
        printf("(none)");
    }
    printf("\n");
}

static int word_complete(const char *word, const int guessed[26]) {
    for (int i = 0; word[i] != '\0'; i++) {
        if (!guessed[word[i] - 'a']) {
            return 0;
        }
    }
    return 1;
}

/* Play one round. Returns 1 for a win, 0 for a loss, -1 if cancelled. */
static int play_round(int category) {
    const char *word = words[category][rand() % WORDS_PER_CATEGORY];
    int guessed[26] = {0};
    int wrong = 0;

    printf("\n🎯 Category: %s | The word has %zu letters.\n",
           categories[category], strlen(word));

    while (wrong < MAX_WRONG && !word_complete(word, guessed)) {
        char input;

        printf("\n%s", hangman_stages[wrong]);
        display_word(word, guessed);
        display_used_letters(guessed);
        printf("Wrong guesses left: %d\n", MAX_WRONG - wrong);
        printf("Enter a letter: ");

        if (scanf(" %c", &input) != 1) {
            printf("\nGame cancelled.\n");
            return -1;
        }
        clear_input_line();

        if (!isalpha((unsigned char)input)) {
            printf("Please enter a letter from a to z.\n");
            continue;
        }

        char letter = (char)tolower((unsigned char)input);
        if (guessed[letter - 'a']) {
            printf("You already guessed '%c'. Try another letter.\n", letter);
            continue;
        }
        guessed[letter - 'a'] = 1;

        if (strchr(word, letter) != NULL) {
            printf("✅ Good guess! '%c' is in the word.\n", letter);
        } else {
            wrong++;
            printf("❌ Sorry, '%c' is not in the word.\n", letter);
        }
    }

    printf("\n%s", hangman_stages[wrong]);

    if (word_complete(word, guessed)) {
        printf("🎉 You win! The word was \"%s\".\n", word);
        return 1;
    }

    printf("💀 You lose! The word was \"%s\".\n", word);
    return 0;
}

static void play_game(int *wins, int *losses) {
    int choice;

    printf("\nChoose a category:\n");
    for (int i = 0; i < CATEGORY_COUNT; i++) {
        printf("%d. %s\n", i + 1, categories[i]);
    }
    printf("%d. Random category\n", CATEGORY_COUNT + 1);

    if (!read_int("Enter your choice: ", &choice)) {
        return;
    }
    if (choice < 1 || choice > CATEGORY_COUNT + 1) {
        printf("Invalid category choice.\n");
        return;
    }

    int category = (choice == CATEGORY_COUNT + 1)
                       ? rand() % CATEGORY_COUNT
                       : choice - 1;

    int result = play_round(category);
    if (result == 1) {
        (*wins)++;
    } else if (result == 0) {
        (*losses)++;
    }
    printf("Session score - Wins: %d | Losses: %d\n", *wins, *losses);
}

int main(void) {
    int choice;
    int wins = 0;
    int losses = 0;

    srand((unsigned int)time(NULL));

    for (;;) {
        printf("\n===== HANGMAN GAME =====\n");
        printf("1. Play Game\n");
        printf("2. How to Play\n");
        printf("3. Exit\n");

        if (!read_int("Enter your choice: ", &choice)) {
            printf("\nGoodbye!\n");
            return 0;
        }

        switch (choice) {
            case 1:
                do {
                    play_game(&wins, &losses);
                } while (read_confirmation("Play again? (y/n): "));
                break;
            case 2:
                printf("\nGuess the hidden word one letter at a time.\n");
                printf("Correct letters are revealed in the word.\n");
                printf("You can make %d wrong guesses before the hangman "
                       "is complete.\n", MAX_WRONG);
                printf("Repeated or invalid guesses do not count against you.\n");
                break;
            case 3:
                printf("Thank you for playing. Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    }
}
