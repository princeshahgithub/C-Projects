#include <stdio.h>

/* Discard the rest of the current input line. */
static void clear_input_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Keep discarding until the end of the line. */
    }
}

/* Read a double, re-prompting on invalid input. Returns 0 on EOF. */
static int read_double(const char *prompt, double *value) {
    for (;;) {
        printf("%s", prompt);
        int result = scanf("%lf", value);
        if (result == 1) {
            return 1;
        }
        if (result == EOF) {
            return 0;
        }
        printf("Invalid number. Please try again.\n");
        clear_input_line();
    }
}

static void calculator(void) {
    char operator;
    double num1, num2, result;

    printf("Enter operator (+, -, *, /): ");
    if (scanf(" %c", &operator) != 1) {
        return; /* EOF: nothing more to do. */
    }

    if (operator != '+' && operator != '-' && operator != '*' && operator != '/') {
        printf("Invalid operator!\n");
        return;
    }

    if (!read_double("Enter first number: ", &num1) ||
        !read_double("Enter second number: ", &num2)) {
        return;
    }

    switch (operator) {
        case '+':
            result = num1 + num2;
            break;
        case '-':
            result = num1 - num2;
            break;
        case '*':
            result = num1 * num2;
            break;
        case '/':
            if (num2 == 0) {
                printf("Division by zero is not allowed.\n");
                return;
            }
            result = num1 / num2;
            break;
        default:
            printf("Invalid operator!\n");
            return;
    }
    printf("Result: %.2lf\n", result);
}

int main(void) {
    calculator();
    return 0;
}
