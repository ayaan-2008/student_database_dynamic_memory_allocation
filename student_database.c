/*
 * ============================================================
 *  Student Record Management System
 *  Demonstrates: malloc, calloc, realloc, free,
 *                dynamic arrays, linked lists, memory tracking
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─────────────────────────────────────────────
   MEMORY TRACKER  (bonus: see every alloc/free)
   ───────────────────────────────────────────── */
static size_t total_allocated   = 0;
static size_t total_freed       = 0;
static size_t current_in_use    = 0;

void *tracked_malloc(size_t size) {
    void *ptr = malloc(size);
    if (ptr) {
        total_allocated += size;
        current_in_use  += size;
    }
    return ptr;
}

void tracked_free(void *ptr, size_t size) {
    if (ptr) {
        total_freed    += size;
        current_in_use -= size;
        free(ptr);
    }
}

void print_memory_stats(void) {
    printf("\n===== Memory Statistics =====\n");
    printf("  Total allocated : %zu bytes\n", total_allocated);
    printf("  Total freed     : %zu bytes\n", total_freed);
    printf("  Currently in use: %zu bytes\n", current_in_use);
    printf("  Leak            : %s\n",
           (total_allocated == total_freed) ? "None ✓" : "YES — check your frees!");
    printf("=============================\n");
}

/* ─────────────────────────────────────────────
   DATA STRUCTURES
   ───────────────────────────────────────────── */

/* Dynamic array of float for storing subject marks */
typedef struct {
    float  *marks;       /* heap-allocated array  */
    int     count;       /* how many marks stored */
    int     capacity;    /* allocated capacity    */
} MarkList;

/* A student node in a singly-linked list */
typedef struct Student {
    int    id;
    char  *name;         /* heap-allocated string */
    int    age;
    char  *branch;       /* heap-allocated string */
    MarkList marks;
    struct Student *next;
} Student;

/* The list head */
typedef struct {
    Student *head;
    int      count;
} StudentList;

/* ─────────────────────────────────────────────
   HELPER: duplicate a string onto the heap
   ───────────────────────────────────────────── */
char *heap_strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char  *copy = (char *)tracked_malloc(len);
    if (!copy) { fprintf(stderr, "Out of memory!\n"); exit(1); }
    memcpy(copy, s, len);
    return copy;
}

/* ─────────────────────────────────────────────
   MARKLIST OPERATIONS
   ───────────────────────────────────────────── */
void marks_init(MarkList *ml) {
    ml->capacity = 4;
    ml->count    = 0;
    ml->marks    = (float *)tracked_malloc(ml->capacity * sizeof(float));
    if (!ml->marks) { fprintf(stderr, "Out of memory!\n"); exit(1); }
}

void marks_add(MarkList *ml, float mark) {
    if (ml->count == ml->capacity) {
        /* REALLOC: double the capacity */
        int    new_cap  = ml->capacity * 2;
        float *new_arr  = (float *)realloc(ml->marks, new_cap * sizeof(float));
        if (!new_arr) { fprintf(stderr, "realloc failed!\n"); exit(1); }
        /* Update tracker (approximate — tracks net growth) */
        total_allocated  += (new_cap - ml->capacity) * sizeof(float);
        current_in_use   += (new_cap - ml->capacity) * sizeof(float);
        ml->marks    = new_arr;
        ml->capacity = new_cap;
    }
    ml->marks[ml->count++] = mark;
}

float marks_average(const MarkList *ml) {
    if (ml->count == 0) return 0.0f;
    float sum = 0;
    for (int i = 0; i < ml->count; i++) sum += ml->marks[i];
    return sum / ml->count;
}

void marks_free(MarkList *ml) {
    tracked_free(ml->marks, ml->capacity * sizeof(float));
    ml->marks    = NULL;
    ml->count    = 0;
    ml->capacity = 0;
}

/* ─────────────────────────────────────────────
   STUDENT OPERATIONS
   ───────────────────────────────────────────── */
Student *student_create(int id, const char *name, int age, const char *branch) {
    Student *s = (Student *)tracked_malloc(sizeof(Student));
    if (!s) { fprintf(stderr, "Out of memory!\n"); exit(1); }
    s->id     = id;
    s->name   = heap_strdup(name);
    s->age    = age;
    s->branch = heap_strdup(branch);
    marks_init(&s->marks);
    s->next   = NULL;
    return s;
}

void student_free(Student *s) {
    if (!s) return;
    tracked_free(s->name,   strlen(s->name)   + 1);
    tracked_free(s->branch, strlen(s->branch) + 1);
    marks_free(&s->marks);
    tracked_free(s, sizeof(Student));
}

void student_print(const Student *s) {
    printf("  ID     : %d\n",   s->id);
    printf("  Name   : %s\n",   s->name);
    printf("  Age    : %d\n",   s->age);
    printf("  Branch : %s\n",   s->branch);
    printf("  Marks  : ");
    for (int i = 0; i < s->marks.count; i++)
        printf("%.1f ", s->marks.marks[i]);
    printf("\n");
    printf("  Average: %.2f\n", marks_average(&s->marks));
}

/* ─────────────────────────────────────────────
   LIST OPERATIONS  (add / find / delete / free)
   ───────────────────────────────────────────── */
void list_init(StudentList *list) {
    list->head  = NULL;
    list->count = 0;
}

void list_add(StudentList *list, Student *s) {
    s->next     = list->head;
    list->head  = s;
    list->count++;
}

Student *list_find(StudentList *list, int id) {
    Student *cur = list->head;
    while (cur) {
        if (cur->id == id) return cur;
        cur = cur->next;
    }
    return NULL;
}

int list_delete(StudentList *list, int id) {
    Student *cur  = list->head;
    Student *prev = NULL;
    while (cur) {
        if (cur->id == id) {
            if (prev) prev->next  = cur->next;
            else      list->head  = cur->next;
            list->count--;
            student_free(cur);
            return 1;   /* success */
        }
        prev = cur;
        cur  = cur->next;
    }
    return 0;   /* not found */
}

void list_print_all(StudentList *list) {
    if (!list->head) { printf("  (no records)\n"); return; }
    int n = 1;
    Student *cur = list->head;
    while (cur) {
        printf("--- Student %d ---\n", n++);
        student_print(cur);
        cur = cur->next;
    }
}

/* Update name of a student — demonstrates free + malloc on a field */
int list_update_name(StudentList *list, int id, const char *new_name) {
    Student *s = list_find(list, id);
    if (!s) return 0;
    tracked_free(s->name, strlen(s->name) + 1);
    s->name = heap_strdup(new_name);
    return 1;
}

void list_free_all(StudentList *list) {
    Student *cur = list->head;
    while (cur) {
        Student *next = cur->next;
        student_free(cur);
        cur = next;
    }
    list->head  = NULL;
    list->count = 0;
}

/* ─────────────────────────────────────────────
   INPUT HELPERS
   ───────────────────────────────────────────── */
void flush_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void read_string(const char *prompt, char *buf, int max) {
    printf("%s", prompt);
    if (!fgets(buf, max, stdin)) buf[0] = '\0';
    buf[strcspn(buf, "\n")] = '\0';   /* strip newline */
}

/* ─────────────────────────────────────────────
   MENU ACTIONS
   ───────────────────────────────────────────── */
static int next_id = 1;   /* auto-increment ID */

void action_add(StudentList *list) {
    char name[64], branch[64];
    int  age;

    read_string("  Enter name   : ", name,   sizeof(name));
    printf("  Enter age    : ");
    scanf("%d", &age); flush_stdin();
    read_string("  Enter branch : ", branch, sizeof(branch));

    Student *s = student_create(next_id++, name, age, branch);

    int n;
    printf("  How many marks to enter? ");
    scanf("%d", &n); flush_stdin();
    for (int i = 0; i < n; i++) {
        float m;
        printf("    Mark %d: ", i + 1);
        scanf("%f", &m); flush_stdin();
        marks_add(&s->marks, m);
    }

    list_add(list, s);
    printf("  ✓ Student added with ID %d\n", s->id);
}

void action_view(StudentList *list) {
    printf("\n=== All Students (%d) ===\n", list->count);
    list_print_all(list);
}

void action_search(StudentList *list) {
    int id;
    printf("  Enter student ID: ");
    scanf("%d", &id); flush_stdin();
    Student *s = list_find(list, id);
    if (s) { printf("\n--- Found ---\n"); student_print(s); }
    else     printf("  Student ID %d not found.\n", id);
}

void action_delete(StudentList *list) {
    int id;
    printf("  Enter student ID to delete: ");
    scanf("%d", &id); flush_stdin();
    if (list_delete(list, id))
        printf("  ✓ Student %d deleted and memory freed.\n", id);
    else
        printf("  Student ID %d not found.\n", id);
}

void action_update(StudentList *list) {
    int  id;
    char new_name[64];
    printf("  Enter student ID to update: ");
    scanf("%d", &id); flush_stdin();
    read_string("  New name: ", new_name, sizeof(new_name));
    if (list_update_name(list, id, new_name))
        printf("  ✓ Name updated (old memory freed, new memory allocated).\n");
    else
        printf("  Student ID %d not found.\n", id);
}

void action_add_mark(StudentList *list) {
    int   id;
    float mark;
    printf("  Enter student ID: ");
    scanf("%d", &id); flush_stdin();
    Student *s = list_find(list, id);
    if (!s) { printf("  Not found.\n"); return; }
    printf("  Enter mark: ");
    scanf("%f", &mark); flush_stdin();
    marks_add(&s->marks, mark);
    printf("  ✓ Mark added. New average: %.2f\n", marks_average(&s->marks));
}

/* ─────────────────────────────────────────────
   MAIN
   ───────────────────────────────────────────── */
int main(void) {
    StudentList list;
    list_init(&list);

    printf("╔══════════════════════════════════════╗\n");
    printf("║  Student Record Management System    ║\n");
    printf("║  (Dynamic Memory Management in C)    ║\n");
    printf("╚══════════════════════════════════════╝\n");

    int choice;
    do {
        printf("\n──── Menu ────\n");
        printf("  1. Add student\n");
        printf("  2. View all students\n");
        printf("  3. Search by ID\n");
        printf("  4. Delete student\n");
        printf("  5. Update student name\n");
        printf("  6. Add mark to student\n");
        printf("  7. Show memory stats\n");
        printf("  0. Exit\n");
        printf("Choice: ");
        scanf("%d", &choice); flush_stdin();

        switch (choice) {
            case 1: action_add(&list);        break;
            case 2: action_view(&list);       break;
            case 3: action_search(&list);     break;
            case 4: action_delete(&list);     break;
            case 5: action_update(&list);     break;
            case 6: action_add_mark(&list);   break;
            case 7: print_memory_stats();     break;
            case 0: break;
            default: printf("  Invalid choice.\n");
        }
    } while (choice != 0);

    /* Free EVERYTHING before exit */
    list_free_all(&list);
    printf("\n✓ All memory freed.\n");
    print_memory_stats();
    return 0;
}