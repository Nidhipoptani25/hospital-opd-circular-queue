/*
 * Hospital OPD Token Queue  --  Circular Queue (array based)
 * 1BAI303 Data Structures and Applications - Capstone AAT
 *
 * The circular queue is written from scratch (no STL / library containers).
 * Every menu action is carried out by a queue operation.
 *
 * Compile:  gcc -Wall -o hospital_opd hospital_opd.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define CAPACITY 8      /* waiting-room chairs (fixed size => wrap-around is visible) */
#define NAME_LEN 30
#define DEPT_LEN 20

typedef struct {
    int  token;
    char name[NAME_LEN];
    int  age;
    char dept[DEPT_LEN];
} Patient;

typedef struct {
    Patient data[CAPACITY];
    int front;   /* index of the patient to be called next      */
    int rear;    /* index where the next patient will be placed */
    int count;   /* patients currently waiting                  */
} CircularQueue;

/* ---------- circular queue core operations ---------- */

void cq_init(CircularQueue *q) { q->front = 0; q->rear = 0; q->count = 0; }

int cq_isEmpty(const CircularQueue *q) { return q->count == 0; }
int cq_isFull(const CircularQueue *q)  { return q->count == CAPACITY; }

/* O(1) */
int cq_enqueue(CircularQueue *q, Patient p) {
    if (cq_isFull(q)) return 0;
    q->data[q->rear] = p;
    q->rear = (q->rear + 1) % CAPACITY;
    q->count++;
    return 1;
}

/* O(1) */
int cq_dequeue(CircularQueue *q, Patient *out) {
    if (cq_isEmpty(q)) return 0;
    *out = q->data[q->front];
    q->front = (q->front + 1) % CAPACITY;
    q->count--;
    return 1;
}

/* O(1) */
int cq_peek(const CircularQueue *q, Patient *out) {
    if (cq_isEmpty(q)) return 0;
    *out = q->data[q->front];
    return 1;
}

/* O(n): linear search by token, returns logical position (0 = front) or -1 */
int cq_find(const CircularQueue *q, int token) {
    for (int i = 0; i < q->count; i++)
        if (q->data[(q->front + i) % CAPACITY].token == token) return i;
    return -1;
}

/* O(n): is the same person already waiting for the same department? */
static int eqIgnoreCase(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}
int cq_hasDuplicate(const CircularQueue *q, const char *name, const char *dept) {
    for (int i = 0; i < q->count; i++) {
        const Patient *p = &q->data[(q->front + i) % CAPACITY];
        if (eqIgnoreCase(p->name, name) && eqIgnoreCase(p->dept, dept)) return 1;
    }
    return 0;
}

/* O(n): cancel a token from anywhere in the queue.
 * Rotate through the queue once; re-enqueue everyone except the target,
 * so relative order of the others is preserved. */
int cq_removeToken(CircularQueue *q, int token, Patient *removed) {
    if (cq_isEmpty(q)) return 0;
    int found = 0, n = q->count;
    for (int i = 0; i < n; i++) {
        Patient p;
        cq_dequeue(q, &p);
        if (!found && p.token == token) { *removed = p; found = 1; }
        else cq_enqueue(q, p);
    }
    return found;
}

/* O(1): patient stepped out -> send the front patient to the back (uses wrap-around) */
int cq_skipFront(CircularQueue *q, Patient *skipped) {
    if (q->count < 2) return 0;       /* nothing to swap with */
    cq_dequeue(q, skipped);
    cq_enqueue(q, *skipped);
    return 1;
}

/* ---------- display ---------- */

void cq_display(const CircularQueue *q) {
    printf("\n  Slot map  (front=%d, rear=%d, waiting=%d/%d)\n", q->front, q->rear, q->count, CAPACITY);
    printf("  +------+----------------------+-----+--------------+---------+\n");
    printf("  | Slot | Patient              | Age | Department   | Token   |\n");
    printf("  +------+----------------------+-----+--------------+---------+\n");
    for (int s = 0; s < CAPACITY; s++) {
        int offset = (s - q->front + CAPACITY) % CAPACITY;
        int occupied = offset < q->count;
        char mark[8] = "";
        if (s == q->front && q->count > 0) strcat(mark, "F");
        if (s == q->rear) strcat(mark, "R");
        if (occupied) {
            const Patient *p = &q->data[s];
            printf("  | %-2d%-2s | %-20s | %-3d | %-12s | T-%03d   |\n",
                   s, mark, p->name, p->age, p->dept, p->token);
        } else {
            printf("  | %-2d%-2s | %-20s | %-3s | %-12s | %-7s |\n", s, mark, "(empty)", "-", "-", "-");
        }
    }
    printf("  +------+----------------------+-----+--------------+---------+\n");
    printf("  F = front (next to be called)   R = rear (next free slot)\n");
}

/* ---------- safe input helpers ---------- */

static void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\n")] = '\0';
}

static int readInt(const char *prompt, int lo, int hi, int *out) {
    char buf[64], *end;
    readLine(prompt, buf, sizeof buf);
    if (buf[0] == '\0') return 0;
    long v = strtol(buf, &end, 10);
    if (*end != '\0' || v < lo || v > hi) return 0;
    *out = (int)v;
    return 1;
}

static int validName(const char *s) {
    int letters = 0;
    for (; *s; s++) {
        if (isalpha((unsigned char)*s)) letters++;
        else if (*s != ' ' && *s != '.' && *s != '\'') return 0;
    }
    return letters > 0;
}

/* ---------- menu actions ---------- */

static int nextToken = 1;
static int totalServed = 0, totalTurnedAway = 0, totalCancelled = 0;

void registerPatient(CircularQueue *q) {
    if (cq_isFull(q)) {
        totalTurnedAway++;
        printf("  [FULL] Waiting room is full (%d/%d). Ask the patient to wait outside.\n", q->count, CAPACITY);
        return;
    }
    Patient p;
    readLine("  Patient name : ", p.name, NAME_LEN);
    if (!validName(p.name)) { printf("  [INVALID] Name must contain letters only.\n"); return; }
    if (!readInt("  Age (0-120)  : ", 0, 120, &p.age)) { printf("  [INVALID] Age must be a number from 0 to 120.\n"); return; }
    readLine("  Department   : ", p.dept, DEPT_LEN);
    if (!validName(p.dept)) { printf("  [INVALID] Department must contain letters only.\n"); return; }
    if (cq_hasDuplicate(q, p.name, p.dept)) {
        printf("  [DUPLICATE] %s is already waiting for %s.\n", p.name, p.dept);
        return;
    }
    p.token = nextToken++;
    cq_enqueue(q, p);
    printf("  [OK] Token T-%03d issued to %s. Position in queue: %d\n", p.token, p.name, q->count);
}

void callNext(CircularQueue *q) {
    Patient p;
    if (!cq_dequeue(q, &p)) { printf("  [EMPTY] No patients are waiting.\n"); return; }
    totalServed++;
    printf("  [CALL] Token T-%03d  %s (age %d) -> %s. Patients still waiting: %d\n",
           p.token, p.name, p.age, p.dept, q->count);
}

void peekNext(const CircularQueue *q) {
    Patient p;
    if (!cq_peek(q, &p)) { printf("  [EMPTY] No patients are waiting.\n"); return; }
    printf("  Next: Token T-%03d  %s (age %d), %s\n", p.token, p.name, p.age, p.dept);
}

void cancelToken(CircularQueue *q) {
    if (cq_isEmpty(q)) { printf("  [EMPTY] No patients are waiting.\n"); return; }
    int t;
    if (!readInt("  Token number to cancel: ", 1, 999999, &t)) { printf("  [INVALID] Enter a valid token number.\n"); return; }
    Patient p;
    if (cq_removeToken(q, t, &p)) {
        totalCancelled++;
        printf("  [OK] Token T-%03d (%s) cancelled.\n", p.token, p.name);
    } else {
        printf("  [NOT FOUND] Token T-%03d is not in the queue.\n", t);
    }
}

void skipFront(CircularQueue *q) {
    Patient p;
    if (cq_isEmpty(q)) { printf("  [EMPTY] No patients are waiting.\n"); return; }
    if (!cq_skipFront(q, &p)) { printf("  [INFO] Only one patient is waiting; nobody to swap with.\n"); return; }
    printf("  [OK] %s (T-%03d) was not present and moved to the back of the queue.\n", p.name, p.token);
}

void searchToken(const CircularQueue *q) {
    int t;
    if (!readInt("  Token number to search: ", 1, 999999, &t)) { printf("  [INVALID] Enter a valid token number.\n"); return; }
    int pos = cq_find(q, t);
    if (pos < 0) printf("  [NOT FOUND] Token T-%03d is not in the queue.\n", t);
    else printf("  [FOUND] Token T-%03d is at position %d. %d patient(s) ahead.\n", t, pos + 1, pos);
}

void summary(const CircularQueue *q) {
    printf("\n  --- Session summary ---\n");
    printf("  Waiting now     : %d / %d\n", q->count, CAPACITY);
    printf("  Patients served : %d\n", totalServed);
    printf("  Cancelled       : %d\n", totalCancelled);
    printf("  Turned away     : %d (queue was full)\n", totalTurnedAway);
    printf("  Tokens issued   : %d\n", nextToken - 1);
}

void loadDemo(CircularQueue *q) {
    const char *names[] = {"Asha Rao", "Ravi Kumar", "Meena Iyer", "John D'Souza", "Fatima Khan"};
    const int   ages[]  = {34, 61, 8, 45, 27};
    const char *depts[] = {"General", "Cardiology", "Paediatrics", "Orthopaedics", "General"};
    int added = 0;
    for (int i = 0; i < 5; i++) {
        if (cq_isFull(q)) break;
        Patient p;
        strcpy(p.name, names[i]); p.age = ages[i]; strcpy(p.dept, depts[i]);
        if (cq_hasDuplicate(q, p.name, p.dept)) continue;
        p.token = nextToken++;
        cq_enqueue(q, p);
        added++;
    }
    printf("  [OK] %d demo patients registered.\n", added);
}

void menu(void) {
    printf("\n=========== HOSPITAL OPD TOKEN QUEUE (Circular Queue) ===========\n");
    printf("  1. Register patient          (enqueue)\n");
    printf("  2. Call next patient         (dequeue)\n");
    printf("  3. Who is next?              (peek)\n");
    printf("  4. Show queue / slot map     (display)\n");
    printf("  5. Cancel a token            (delete from middle)\n");
    printf("  6. Patient absent - send to back (rotate)\n");
    printf("  7. Search a token\n");
    printf("  8. Session summary\n");
    printf("  9. Load demo patients\n");
    printf("  0. Exit\n");
}

int main(void) {
    CircularQueue q;
    cq_init(&q);
    int choice;
    for (;;) {
        menu();
        if (!readInt("Choice: ", 0, 9, &choice)) {
            if (feof(stdin)) break;
            printf("  [INVALID] Enter a number from 0 to 9.\n");
            continue;
        }
        switch (choice) {
            case 1: registerPatient(&q); break;
            case 2: callNext(&q);        break;
            case 3: peekNext(&q);        break;
            case 4: cq_display(&q);      break;
            case 5: cancelToken(&q);     break;
            case 6: skipFront(&q);       break;
            case 7: searchToken(&q);     break;
            case 8: summary(&q);         break;
            case 9: loadDemo(&q);        break;
            case 0: summary(&q); printf("  Goodbye.\n"); return 0;
        }
    }
    return 0;
}