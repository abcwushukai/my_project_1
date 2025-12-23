#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define NAME_LEN 64
#define MAJOR_LEN 64
#define LINE_LEN 256

typedef struct {
    int id;
    char name[NAME_LEN];
    int age;
    char major[MAJOR_LEN];
} Student;

static void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n > 0 && s[n - 1] == '\n') {
        s[n - 1] = '\0';
    }
}

static void read_line(const char *prompt, char *buf, size_t size) {
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buf, (int)size, stdin)) {
            clearerr(stdin);
            continue;
        }
        trim_newline(buf);
        return;
    }
}

static int read_int(const char *prompt, int *out, int allow_empty) {
    char line[LINE_LEN];
    for (;;) {
        read_line(prompt, line, sizeof(line));
        if (allow_empty && line[0] == '\0') {
            return 0;
        }
        char *end = NULL;
        errno = 0;
        long v = strtol(line, &end, 10);
        if (errno == 0 && end && *end == '\0') {
            *out = (int)v;
            return 1;
        }
        printf("Invalid number, try again.\n");
    }
}

static int find_index_by_id(const Student *arr, size_t count, int id) {
    for (size_t i = 0; i < count; i++) {
        if (arr[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

static int load_students(const char *path, Student **arr, size_t *count) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return 0;
    }

    char line[LINE_LEN];
    size_t cap = 0;
    *count = 0;
    *arr = NULL;

    while (fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (line[0] == '\0') {
            continue;
        }
        Student s;
        char *p = line;

        char *id_str = strsep(&p, ",");
        char *name_str = strsep(&p, ",");
        char *age_str = strsep(&p, ",");
        char *major_str = p;

        if (!id_str || !name_str || !age_str || !major_str) {
            continue;
        }

        s.id = atoi(id_str);
        s.age = atoi(age_str);
        strncpy(s.name, name_str, sizeof(s.name) - 1);
        s.name[sizeof(s.name) - 1] = '\0';
        strncpy(s.major, major_str, sizeof(s.major) - 1);
        s.major[sizeof(s.major) - 1] = '\0';

        if (*count == cap) {
            size_t new_cap = cap == 0 ? 8 : cap * 2;
            Student *tmp = realloc(*arr, new_cap * sizeof(Student));
            if (!tmp) {
                fclose(fp);
                return -1;
            }
            *arr = tmp;
            cap = new_cap;
        }
        (*arr)[(*count)++] = s;
    }

    fclose(fp);
    return 0;
}

static int save_students(const char *path, const Student *arr, size_t count) {
    FILE *fp = fopen(path, "w");
    if (!fp) {
        return -1;
    }
    for (size_t i = 0; i < count; i++) {
        fprintf(fp, "%d,%s,%d,%s\n", arr[i].id, arr[i].name, arr[i].age, arr[i].major);
    }
    fclose(fp);
    return 0;
}

static void list_students(const Student *arr, size_t count) {
    if (count == 0) {
        printf("No students.\n");
        return;
    }
    printf("%-6s %-20s %-5s %-20s\n", "ID", "Name", "Age", "Major");
    printf("---------------------------------------------------------\n");
    for (size_t i = 0; i < count; i++) {
        printf("%-6d %-20s %-5d %-20s\n", arr[i].id, arr[i].name, arr[i].age, arr[i].major);
    }
}

static void add_student(Student **arr, size_t *count) {
    int id = 0;
    if (!read_int("ID: ", &id, 0)) {
        return;
    }
    if (find_index_by_id(*arr, *count, id) >= 0) {
        printf("ID already exists.\n");
        return;
    }

    Student s;
    s.id = id;
    read_line("Name: ", s.name, sizeof(s.name));
    if (!read_int("Age: ", &s.age, 0)) {
        return;
    }
    read_line("Major: ", s.major, sizeof(s.major));

    size_t cap = *count + 1;
    Student *tmp = realloc(*arr, cap * sizeof(Student));
    if (!tmp) {
        printf("Out of memory.\n");
        return;
    }
    *arr = tmp;
    (*arr)[(*count)++] = s;
    printf("Student added.\n");
}

static void find_student(const Student *arr, size_t count) {
    int id = 0;
    if (!read_int("Search ID: ", &id, 0)) {
        return;
    }
    int idx = find_index_by_id(arr, count, id);
    if (idx < 0) {
        printf("Not found.\n");
        return;
    }
    printf("ID: %d\nName: %s\nAge: %d\nMajor: %s\n",
           arr[idx].id, arr[idx].name, arr[idx].age, arr[idx].major);
}

static void update_student(Student *arr, size_t count) {
    int id = 0;
    if (!read_int("Update ID: ", &id, 0)) {
        return;
    }
    int idx = find_index_by_id(arr, count, id);
    if (idx < 0) {
        printf("Not found.\n");
        return;
    }

    char line[LINE_LEN];
    printf("Press Enter to keep existing values.\n");

    read_line("New name: ", line, sizeof(line));
    if (line[0] != '\0') {
        strncpy(arr[idx].name, line, sizeof(arr[idx].name) - 1);
        arr[idx].name[sizeof(arr[idx].name) - 1] = '\0';
    }

    int age = 0;
    if (read_int("New age: ", &age, 1)) {
        arr[idx].age = age;
    }

    read_line("New major: ", line, sizeof(line));
    if (line[0] != '\0') {
        strncpy(arr[idx].major, line, sizeof(arr[idx].major) - 1);
        arr[idx].major[sizeof(arr[idx].major) - 1] = '\0';
    }

    printf("Student updated.\n");
}

static void delete_student(Student *arr, size_t *count) {
    int id = 0;
    if (!read_int("Delete ID: ", &id, 0)) {
        return;
    }
    int idx = find_index_by_id(arr, *count, id);
    if (idx < 0) {
        printf("Not found.\n");
        return;
    }
    for (size_t i = (size_t)idx; i + 1 < *count; i++) {
        arr[i] = arr[i + 1];
    }
    (*count)--;
    printf("Student deleted.\n");
}

static void print_menu(void) {
    printf("\n=== Student Management System ===\n");
    printf("1) Add student\n");
    printf("2) List students\n");
    printf("3) Find student\n");
    printf("4) Update student\n");
    printf("5) Delete student\n");
    printf("6) Save\n");
    printf("0) Exit\n");
}

int main(void) {
    const char *data_path = "students.csv";
    Student *students = NULL;
    size_t count = 0;

    if (load_students(data_path, &students, &count) < 0) {
        printf("Failed to load data.\n");
        free(students);
        return 1;
    }

    for (;;) {
        print_menu();
        int choice = 0;
        if (!read_int("Choose: ", &choice, 0)) {
            continue;
        }
        switch (choice) {
            case 1:
                add_student(&students, &count);
                break;
            case 2:
                list_students(students, count);
                break;
            case 3:
                find_student(students, count);
                break;
            case 4:
                update_student(students, count);
                break;
            case 5:
                delete_student(students, &count);
                break;
            case 6:
                if (save_students(data_path, students, count) == 0) {
                    printf("Saved.\n");
                } else {
                    printf("Save failed.\n");
                }
                break;
            case 0:
                if (save_students(data_path, students, count) == 0) {
                    printf("Saved. Bye!\n");
                } else {
                    printf("Save failed. Bye!\n");
                }
                free(students);
                return 0;
            default:
                printf("Unknown option.\n");
        }
    }
}
