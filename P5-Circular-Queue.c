#include <stdio.h>

#define MAX 5

static int queue[MAX];
static int front = -1;
static int rear = -1;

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

static void enqueue(int value) {
    if ((rear + 1) % MAX == front) {
        printf("Queue is full!\n");
        return;
    }
    if (front == -1) {
        front = 0;
    }
    rear = (rear + 1) % MAX;
    queue[rear] = value;
    printf("Inserted %d\n", value);
}

static void dequeue(void) {
    if (front == -1) {
        printf("Queue is empty!\n");
        return;
    }
    printf("Deleted %d\n", queue[front]);
    if (front == rear) {
        front = rear = -1;
    } else {
        front = (front + 1) % MAX;
    }
}

static void display(void) {
    if (front == -1) {
        printf("Queue is empty!\n");
        return;
    }
    printf("Queue elements: ");
    int i = front;
    for (;;) {
        printf("%d ", queue[i]);
        if (i == rear) {
            break;
        }
        i = (i + 1) % MAX;
    }
    printf("\n");
}

int main(void) {
    int choice, value;

    for (;;) {
        printf("\n1. Enqueue\n2. Dequeue\n3. Display\n4. Exit\n");

        if (!read_int("Enter your choice: ", &choice)) {
            return 0;
        }

        switch (choice) {
            case 1:
                if (!read_int("Enter value to insert: ", &value)) {
                    return 0;
                }
                enqueue(value);
                break;
            case 2:
                dequeue();
                break;
            case 3:
                display();
                break;
            case 4:
                return 0;
            default:
                printf("Invalid choice! Please try again.\n");
        }
    }
}
