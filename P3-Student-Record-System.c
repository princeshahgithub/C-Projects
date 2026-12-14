#include <stdio.h>

#define MAX_STUDENTS 100
#define NAME_SIZE 50

typedef struct {
    char name[NAME_SIZE];
    int roll_no;
    float marks;
} Student;

static Student students[MAX_STUDENTS];
static int count = 0;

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

/* Read a float, re-prompting on invalid input. Returns 0 on EOF. */
static int read_float(const char *prompt, float *value) {
    for (;;) {
        printf("%s", prompt);
        int result = scanf("%f", value);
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

static int find_student(int roll_no) {
    for (int i = 0; i < count; i++) {
        if (students[i].roll_no == roll_no) {
            return i;
        }
    }
    return -1;
}

static void add_student(void) {
    do {
        if (count >= MAX_STUDENTS) {
            printf("⚠️ Cannot add more students! Database is full.\n");
        } else {
            Student student;

            printf("\n📌 Adding a New Student:\n");
            printf("Enter Name (single word): ");
            /* %49s keeps the input inside name[50], including the '\0'. */
            if (scanf("%49s", student.name) != 1) {
                return;
            }

            if (!read_int("Enter Roll No: ", &student.roll_no)) {
                return;
            }
            if (student.roll_no <= 0) {
                printf("❌ Roll No must be a positive number. Student not added.\n");
            } else if (find_student(student.roll_no) != -1) {
                printf("❌ A student with Roll No %d already exists. Student not added.\n",
                       student.roll_no);
            } else {
                for (;;) {
                    if (!read_float("Enter Marks (0-100): ", &student.marks)) {
                        return;
                    }
                    if (student.marks >= 0 && student.marks <= 100) {
                        break;
                    }
                    printf("❌ Marks must be between 0 and 100.\n");
                }
                students[count++] = student;
                printf("✅ Student added successfully!\n");
            }
        }
    } while (read_confirmation("Do you want to add another student? (y/n): "));
}

static void search_student(void) {
    int roll;

    printf("\n🔍 Search Student by Roll No:\n");
    if (!read_int("Enter Roll No: ", &roll)) {
        return;
    }

    int index = find_student(roll);
    if (index == -1) {
        printf("❌ Student with Roll No %d not found!\n", roll);
    } else {
        printf("✅ Student Found!\n");
        printf("📌 Name: %s | Roll No: %d | Marks: %.2f\n",
               students[index].name, students[index].roll_no, students[index].marks);
    }
}

static void display_students(void) {
    int sub_choice;

    if (count == 0) {
        printf("⚠️ No students to display!\n");
        return;
    }

    for (;;) {
        printf("\n📋 Display Options:\n");
        printf("1. Show All Students\n2. Show a Specific Student\n3. Go Back\n");

        if (!read_int("Enter your choice: ", &sub_choice)) {
            return;
        }

        switch (sub_choice) {
            case 1:
                printf("\n📚 Student Records:\n");
                for (int i = 0; i < count; i++) {
                    printf("📌 Name: %s | Roll No: %d | Marks: %.2f\n",
                           students[i].name, students[i].roll_no, students[i].marks);
                }
                break;
            case 2:
                search_student();
                break;
            case 3:
                return;
            default:
                printf("⚠️ Invalid choice! Please try again.\n");
        }
    }
}

static void delete_student(void) {
    int roll;

    printf("\n🗑 Delete Student Record:\n");
    if (!read_int("Enter Roll No to delete: ", &roll)) {
        return;
    }

    int index = find_student(roll);
    if (index == -1) {
        printf("❌ Student with Roll No %d not found!\n", roll);
        return;
    }

    if (!read_confirmation("⚠️ Are you sure you want to delete this record? (y/n): ")) {
        printf("❌ Deletion cancelled.\n");
        return;
    }

    for (int i = index; i < count - 1; i++) {
        students[i] = students[i + 1];
    }
    count--;
    printf("✅ Student record deleted successfully!\n");
}

int main(void) {
    int choice;

    for (;;) {
        printf("\n🎓 Student Record System - Main Menu\n");
        printf("1️⃣ Add Student\n2️⃣ Display Students\n3️⃣ Search Student\n"
               "4️⃣ Delete Student\n5️⃣ Exit\n");

        if (!read_int("Enter choice: ", &choice)) {
            printf("\n🚪 Exiting...\n");
            return 0;
        }

        switch (choice) {
            case 1: add_student(); break;
            case 2: display_students(); break;
            case 3: search_student(); break;
            case 4: delete_student(); break;
            case 5: printf("🚪 Exiting...\n"); return 0;
            default: printf("⚠️ Invalid choice! Try again.\n");
        }
    }
}
