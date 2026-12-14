#include <stdio.h>

#define MAX_BOOKS 100
#define TEXT_SIZE 50

typedef struct {
    char title[TEXT_SIZE];
    char author[TEXT_SIZE];
    int id;
} Book;

static Book books[MAX_BOOKS];
static int book_count = 0;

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

static int find_book(int id) {
    for (int i = 0; i < book_count; i++) {
        if (books[i].id == id) {
            return i;
        }
    }
    return -1;
}

static void add_book(void) {
    do {
        if (book_count >= MAX_BOOKS) {
            printf("Library is full!\n");
        } else {
            Book book;

            /* %49s keeps the input inside the 50-byte fields, including '\0'. */
            printf("Enter Book Title (single word): ");
            if (scanf("%49s", book.title) != 1) {
                return;
            }
            printf("Enter Author (single word): ");
            if (scanf("%49s", book.author) != 1) {
                return;
            }
            if (!read_int("Enter Book ID: ", &book.id)) {
                return;
            }

            if (book.id <= 0) {
                printf("Book ID must be a positive number. Book not added.\n");
            } else if (find_book(book.id) != -1) {
                printf("A book with ID %d already exists. Book not added.\n", book.id);
            } else {
                books[book_count++] = book;
                printf("Book added successfully!\n");
            }
        }
    } while (read_confirmation("Do you want to add another book? (y/n): "));
}

static void search_book(void) {
    int id;

    if (!read_int("Enter Book ID to search: ", &id)) {
        return;
    }

    int index = find_book(id);
    if (index == -1) {
        printf("Book with ID %d not found!\n", id);
    } else {
        printf("Book Found!\nTitle: %s | Author: %s | ID: %d\n",
               books[index].title, books[index].author, books[index].id);
    }
}

static void display_books(void) {
    int sub_choice;

    if (book_count == 0) {
        printf("No books to display!\n");
        return;
    }

    for (;;) {
        printf("\n1. Show All Books\n2. Show a Specific Book\n3. Go Back\n");

        if (!read_int("Enter your choice: ", &sub_choice)) {
            return;
        }

        switch (sub_choice) {
            case 1:
                for (int i = 0; i < book_count; i++) {
                    printf("Title: %s | Author: %s | ID: %d\n",
                           books[i].title, books[i].author, books[i].id);
                }
                break;
            case 2:
                search_book();
                break;
            case 3:
                return;
            default:
                printf("Invalid choice! Try again.\n");
        }
    }
}

static void delete_book(void) {
    int id;

    if (!read_int("Enter Book ID to delete: ", &id)) {
        return;
    }

    int index = find_book(id);
    if (index == -1) {
        printf("Book with ID %d not found!\n", id);
        return;
    }

    if (!read_confirmation("Are you sure you want to delete this book? (y/n): ")) {
        printf("Deletion cancelled.\n");
        return;
    }

    for (int i = index; i < book_count - 1; i++) {
        books[i] = books[i + 1];
    }
    book_count--;
    printf("Book deleted successfully!\n");
}

int main(void) {
    int choice;

    for (;;) {
        printf("\n1. Add Book\n2. Display Books\n3. Search Book\n"
               "4. Delete Book\n5. Exit\n");

        if (!read_int("Enter choice: ", &choice)) {
            return 0;
        }

        switch (choice) {
            case 1: add_book(); break;
            case 2: display_books(); break;
            case 3: search_book(); break;
            case 4: delete_book(); break;
            case 5: return 0;
            default: printf("Invalid choice! Try again.\n");
        }
    }
}
