// #8
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 16
#define KEY_SIZE 50
#define VALUE_SIZE 100
#define LINE_SIZE 256

typedef struct Entry {
    char key[KEY_SIZE];
    char value[VALUE_SIZE];
    struct Entry *next;
} Entry;

static Entry *table[TABLE_SIZE];
static int entry_count = 0;

static unsigned int hash_key(const char *key) {
    unsigned long hash = 5381;
    int ch;
    while ((ch = (unsigned char)*key++) != '\0') {
        hash = hash * 33 + (unsigned long)ch;
    }
    return (unsigned int)(hash % TABLE_SIZE);
}

static Entry *find_entry(const char *key) {
    Entry *current = table[hash_key(key)];
    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static int insert_entry(const char *key, const char *value) {
    unsigned int index = hash_key(key);
    Entry *existing = find_entry(key);
    Entry *entry;
    if (existing != NULL) {
        strncpy(existing->value, value, VALUE_SIZE - 1);
        existing->value[VALUE_SIZE - 1] = '\0';
        return 0;
    }
    entry = (Entry *)malloc(sizeof(Entry));
    if (entry == NULL) {
        return -1;
    }
    strncpy(entry->key, key, KEY_SIZE - 1);
    entry->key[KEY_SIZE - 1] = '\0';
    strncpy(entry->value, value, VALUE_SIZE - 1);
    entry->value[VALUE_SIZE - 1] = '\0';
    entry->next = table[index];
    table[index] = entry;
    entry_count++;
    return 1;
}

static int delete_entry(const char *key) {
    unsigned int index = hash_key(key);
    Entry *current = table[index];
    Entry *previous = NULL;
    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            if (previous == NULL) {
                table[index] = current->next;
            } else {
                previous->next = current->next;
            }
            free(current);
            entry_count--;
            return 1;
        }
        previous = current;
        current = current->next;
    }
    return 0;
}

static void display_table(void) {
    int i;
    if (entry_count == 0) {
        printf("\nThe hash table is empty.\n");
        return;
    }
    printf("\nHash Table (%d entries, %d buckets)\n", entry_count, TABLE_SIZE);
    for (i = 0; i < TABLE_SIZE; i++) {
        Entry *current = table[i];
        printf("Bucket %2d: ", i);
        if (current == NULL) {
            printf("(empty)\n");
            continue;
        }
        while (current != NULL) {
            printf("[%s = %s]", current->key, current->value);
            if (current->next != NULL) {
                printf(" -> ");
            }
            current = current->next;
        }
        printf("\n");
    }
}

static void show_statistics(void) {
    int i;
    int used_buckets = 0;
    int longest_chain = 0;
    int collisions = 0;
    for (i = 0; i < TABLE_SIZE; i++) {
        Entry *current = table[i];
        int chain_length = 0;
        while (current != NULL) {
            chain_length++;
            current = current->next;
        }
        if (chain_length > 0) {
            used_buckets++;
            collisions += chain_length - 1;
        }
        if (chain_length > longest_chain) {
            longest_chain = chain_length;
        }
    }
    printf("\nStatistics\n");
    printf("Entries: %d\n", entry_count);
    printf("Buckets: %d (%d used, %d empty)\n", TABLE_SIZE, used_buckets,
           TABLE_SIZE - used_buckets);
    printf("Load factor: %.2f\n", (double)entry_count / TABLE_SIZE);
    printf("Longest chain: %d\n", longest_chain);
    printf("Collisions handled by chaining: %d\n", collisions);
}

static void load_sample_data(void) {
    static const char *samples[][2] = {
        {"name", "Prince"},
        {"language", "C"},
        {"project", "Hash Table"},
        {"city", "Mumbai"},
        {"country", "India"},
        {"fruit", "Mango"},
        {"animal", "Elephant"},
        {"color", "Blue"}
    };
    size_t i;
    int added = 0;
    for (i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        if (insert_entry(samples[i][0], samples[i][1]) == 1) {
            added++;
        }
    }
    printf("\nSample data loaded: %d new entries added.\n", added);
}

static void free_table(void) {
    int i;
    for (i = 0; i < TABLE_SIZE; i++) {
        Entry *current = table[i];
        while (current != NULL) {
            Entry *next = current->next;
            free(current);
            current = next;
        }
        table[i] = NULL;
    }
    entry_count = 0;
}

static int read_line(const char *prompt, char *buffer, size_t size) {
    size_t length;
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return 1;
}

static int read_choice(void) {
    char line[LINE_SIZE];
    char *end;
    long choice;
    if (!read_line("Enter choice: ", line, sizeof(line))) {
        return -1;
    }
    choice = strtol(line, &end, 10);
    if (end == line || *end != '\0') {
        return 0;
    }
    return (int)choice;
}

int main(void) {
    int choice;
    printf("Hash Table Key-Value Store\n");
    printf("Keys are hashed into %d buckets. Collisions are handled by chaining.\n",
           TABLE_SIZE);
    while (1) {
        printf("\nMain Menu\n");
        printf("1. Insert or update entry\n");
        printf("2. Search by key\n");
        printf("3. Delete by key\n");
        printf("4. Display hash table\n");
        printf("5. Show statistics\n");
        printf("6. Load sample data\n");
        printf("7. Exit\n");
        choice = read_choice();
        if (choice == -1) {
            printf("\nExiting...\n");
            break;
        }
        if (choice == 1) {
            char key[LINE_SIZE];
            char value[LINE_SIZE];
            int result;
            if (!read_line("Enter key: ", key, sizeof(key))) {
                printf("\nExiting...\n");
                break;
            }
            if (key[0] == '\0') {
                printf("Key cannot be empty. Entry not added.\n");
                continue;
            }
            if (!read_line("Enter value: ", value, sizeof(value))) {
                printf("\nExiting...\n");
                break;
            }
            result = insert_entry(key, value);
            if (result == 1) {
                printf("Inserted \"%s\" into bucket %u.\n", key, hash_key(key));
            } else if (result == 0) {
                printf("Key \"%s\" already existed. Value updated.\n", key);
            } else {
                printf("Out of memory. Entry not added.\n");
            }
        } else if (choice == 2) {
            char key[LINE_SIZE];
            Entry *entry;
            if (!read_line("Enter key to search: ", key, sizeof(key))) {
                printf("\nExiting...\n");
                break;
            }
            entry = find_entry(key);
            if (entry != NULL) {
                printf("Found in bucket %u: %s = %s\n", hash_key(key),
                       entry->key, entry->value);
            } else {
                printf("Key \"%s\" not found.\n", key);
            }
        } else if (choice == 3) {
            char key[LINE_SIZE];
            if (!read_line("Enter key to delete: ", key, sizeof(key))) {
                printf("\nExiting...\n");
                break;
            }
            if (delete_entry(key)) {
                printf("Deleted \"%s\".\n", key);
            } else {
                printf("Key \"%s\" not found. Nothing deleted.\n", key);
            }
        } else if (choice == 4) {
            display_table();
        } else if (choice == 5) {
            show_statistics();
        } else if (choice == 6) {
            load_sample_data();
        } else if (choice == 7) {
            printf("Exiting...\n");
            break;
        } else {
            printf("Invalid choice! Try again.\n");
        }
    }
    free_table();
    return 0;
}
