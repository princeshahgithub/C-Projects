// #9
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CITIES 20
#define NAME_SIZE 50
#define LINE_SIZE 256

typedef struct Edge {
    int to;
    int distance;
    struct Edge *next;
} Edge;

static char cities[MAX_CITIES][NAME_SIZE];
static Edge *adjacency[MAX_CITIES];
static int city_count = 0;
static int road_count = 0;

static int find_city(const char *name) {
    int i;
    for (i = 0; i < city_count; i++) {
        if (strcmp(cities[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

static int add_city(const char *name) {
    int existing = find_city(name);
    if (existing != -1) {
        return existing;
    }
    if (city_count >= MAX_CITIES) {
        return -1;
    }
    strncpy(cities[city_count], name, NAME_SIZE - 1);
    cities[city_count][NAME_SIZE - 1] = '\0';
    adjacency[city_count] = NULL;
    return city_count++;
}

static Edge *find_edge(int from, int to) {
    Edge *current = adjacency[from];
    while (current != NULL) {
        if (current->to == to) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

static int add_directed_edge(int from, int to, int distance) {
    Edge *edge = (Edge *)malloc(sizeof(Edge));
    if (edge == NULL) {
        return 0;
    }
    edge->to = to;
    edge->distance = distance;
    edge->next = adjacency[from];
    adjacency[from] = edge;
    return 1;
}

static int add_road(const char *from_name, const char *to_name, int distance) {
    int from = add_city(from_name);
    int to = add_city(to_name);
    Edge *forward;
    Edge *backward;
    if (from == -1 || to == -1 || from == to || distance <= 0) {
        return -1;
    }
    forward = find_edge(from, to);
    if (forward != NULL) {
        backward = find_edge(to, from);
        forward->distance = distance;
        if (backward != NULL) {
            backward->distance = distance;
        }
        return 0;
    }
    if (!add_directed_edge(from, to, distance)) {
        return -1;
    }
    if (!add_directed_edge(to, from, distance)) {
        return -1;
    }
    road_count++;
    return 1;
}

static void display_map(void) {
    int i;
    if (city_count == 0) {
        printf("\nThe map is empty. Load sample data or add a road first.\n");
        return;
    }
    printf("\nMap (%d cities, %d roads)\n", city_count, road_count);
    for (i = 0; i < city_count; i++) {
        Edge *current = adjacency[i];
        printf("%s -> ", cities[i]);
        if (current == NULL) {
            printf("(no roads)\n");
            continue;
        }
        while (current != NULL) {
            printf("%s (%d km)", cities[current->to], current->distance);
            if (current->next != NULL) {
                printf(", ");
            }
            current = current->next;
        }
        printf("\n");
    }
}

static void shortest_path(int start, int goal) {
    int distance[MAX_CITIES];
    int previous[MAX_CITIES];
    int visited[MAX_CITIES];
    int path[MAX_CITIES];
    int path_length = 0;
    int i;
    for (i = 0; i < city_count; i++) {
        distance[i] = INT_MAX;
        previous[i] = -1;
        visited[i] = 0;
    }
    distance[start] = 0;
    while (1) {
        int current = -1;
        int best = INT_MAX;
        Edge *edge;
        for (i = 0; i < city_count; i++) {
            if (!visited[i] && distance[i] < best) {
                best = distance[i];
                current = i;
            }
        }
        if (current == -1) {
            break;
        }
        visited[current] = 1;
        if (current == goal) {
            break;
        }
        edge = adjacency[current];
        while (edge != NULL) {
            int candidate = distance[current] + edge->distance;
            if (candidate < distance[edge->to]) {
                distance[edge->to] = candidate;
                previous[edge->to] = current;
            }
            edge = edge->next;
        }
    }
    if (distance[goal] == INT_MAX) {
        printf("\nNo route exists from %s to %s.\n", cities[start], cities[goal]);
        return;
    }
    i = goal;
    while (i != -1) {
        path[path_length++] = i;
        i = previous[i];
    }
    printf("\nShortest route from %s to %s: %d km\n", cities[start],
           cities[goal], distance[goal]);
    for (i = path_length - 1; i >= 0; i--) {
        printf("%s", cities[path[i]]);
        if (i > 0) {
            printf(" -> ");
        }
    }
    printf("\n");
}

static void breadth_first(int start) {
    int visited[MAX_CITIES] = {0};
    int queue[MAX_CITIES];
    int front = 0;
    int rear = 0;
    visited[start] = 1;
    queue[rear++] = start;
    printf("\nBreadth-first traversal from %s:\n", cities[start]);
    while (front < rear) {
        int current = queue[front++];
        Edge *edge = adjacency[current];
        printf("%s", cities[current]);
        if (front < rear || edge != NULL) {
            printf(" ");
        }
        while (edge != NULL) {
            if (!visited[edge->to]) {
                visited[edge->to] = 1;
                queue[rear++] = edge->to;
            }
            edge = edge->next;
        }
    }
    printf("\n");
}

static void depth_first_visit(int current, int visited[]) {
    Edge *edge = adjacency[current];
    visited[current] = 1;
    printf("%s ", cities[current]);
    while (edge != NULL) {
        if (!visited[edge->to]) {
            depth_first_visit(edge->to, visited);
        }
        edge = edge->next;
    }
}

static void depth_first(int start) {
    int visited[MAX_CITIES] = {0};
    printf("\nDepth-first traversal from %s:\n", cities[start]);
    depth_first_visit(start, visited);
    printf("\n");
}

static void load_sample_data(void) {
    static const struct {
        const char *from;
        const char *to;
        int distance;
    } roads[] = {
        {"Mumbai", "Pune", 150},
        {"Mumbai", "Nashik", 170},
        {"Pune", "Nashik", 210},
        {"Pune", "Kolhapur", 230},
        {"Nashik", "Aurangabad", 190},
        {"Aurangabad", "Nagpur", 480},
        {"Pune", "Solapur", 250},
        {"Solapur", "Hyderabad", 300},
        {"Kolhapur", "Belagavi", 110},
        {"Belagavi", "Hubli", 100},
        {"Hubli", "Bengaluru", 410},
        {"Hyderabad", "Bengaluru", 570}
    };
    size_t i;
    int added = 0;
    for (i = 0; i < sizeof(roads) / sizeof(roads[0]); i++) {
        if (add_road(roads[i].from, roads[i].to, roads[i].distance) == 1) {
            added++;
        }
    }
    printf("\nSample map loaded: %d new roads added. The map now has %d cities and %d roads.\n",
           added, city_count, road_count);
}

static void free_graph(void) {
    int i;
    for (i = 0; i < city_count; i++) {
        Edge *current = adjacency[i];
        while (current != NULL) {
            Edge *next = current->next;
            free(current);
            current = next;
        }
        adjacency[i] = NULL;
    }
    city_count = 0;
    road_count = 0;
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

static int read_number(const char *prompt, int *value) {
    char line[LINE_SIZE];
    char *end;
    long number;
    if (!read_line(prompt, line, sizeof(line))) {
        return 0;
    }
    number = strtol(line, &end, 10);
    if (end == line || *end != '\0' || number > INT_MAX || number < INT_MIN) {
        return -1;
    }
    *value = (int)number;
    return 1;
}

int main(void) {
    int choice;
    printf("Graph Path Finder\n");
    printf("Cities are vertices and roads are weighted edges. Shortest routes use Dijkstra's algorithm.\n");
    while (1) {
        int status;
        printf("\nMain Menu\n");
        printf("1. Add road between two cities\n");
        printf("2. Find shortest route\n");
        printf("3. Display map\n");
        printf("4. Breadth-first traversal\n");
        printf("5. Depth-first traversal\n");
        printf("6. Load sample map\n");
        printf("7. Exit\n");
        status = read_number("Enter choice: ", &choice);
        if (status == 0) {
            printf("\nExiting...\n");
            break;
        }
        if (status == -1) {
            printf("Invalid choice! Try again.\n");
            continue;
        }
        if (choice == 1) {
            char from[LINE_SIZE];
            char to[LINE_SIZE];
            int distance;
            int result;
            if (!read_line("Enter first city: ", from, sizeof(from)) ||
                !read_line("Enter second city: ", to, sizeof(to))) {
                printf("\nExiting...\n");
                break;
            }
            if (from[0] == '\0' || to[0] == '\0') {
                printf("City names cannot be empty. Road not added.\n");
                continue;
            }
            status = read_number("Enter distance in km: ", &distance);
            if (status == 0) {
                printf("\nExiting...\n");
                break;
            }
            if (status == -1 || distance <= 0) {
                printf("Distance must be a positive number. Road not added.\n");
                continue;
            }
            result = add_road(from, to, distance);
            if (result == 1) {
                printf("Road added: %s <-> %s (%d km).\n", from, to, distance);
            } else if (result == 0) {
                printf("Road already existed. Distance updated to %d km.\n", distance);
            } else {
                printf("Road not added. Check the city names and the %d city limit.\n",
                       MAX_CITIES);
            }
        } else if (choice == 2 || choice == 4 || choice == 5) {
            char from[LINE_SIZE];
            int start;
            if (!read_line("Enter starting city: ", from, sizeof(from))) {
                printf("\nExiting...\n");
                break;
            }
            start = find_city(from);
            if (start == -1) {
                printf("City \"%s\" is not on the map.\n", from);
                continue;
            }
            if (choice == 4) {
                breadth_first(start);
            } else if (choice == 5) {
                depth_first(start);
            } else {
                char to[LINE_SIZE];
                int goal;
                if (!read_line("Enter destination city: ", to, sizeof(to))) {
                    printf("\nExiting...\n");
                    break;
                }
                goal = find_city(to);
                if (goal == -1) {
                    printf("City \"%s\" is not on the map.\n", to);
                    continue;
                }
                shortest_path(start, goal);
            }
        } else if (choice == 3) {
            display_map();
        } else if (choice == 6) {
            load_sample_data();
        } else if (choice == 7) {
            printf("Exiting...\n");
            break;
        } else {
            printf("Invalid choice! Try again.\n");
        }
    }
    free_graph();
    return 0;
}
