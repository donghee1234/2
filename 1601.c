#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STUDENTS 40000
#define NAME_LEN 64

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;
    int korean, english, math, total;
} Student;

static long long cmp_count = 0;          /* 이름 비교 횟수 (strcmp 1회 = 1) */

static int name_cmp(const char *a, const char *b) {
    cmp_count++;
    return strcmp(a, b);
}

/* ---------- CSV 읽기 ---------- */
static int load_csv(const char *path, Student *arr) {
    FILE *fp = fopen(path, "r");
    char line[256];
    int n = 0;
    if (!fp) return -1;
    if (!fgets(line, sizeof line, fp)) return 0;                    /* 헤더 건너뛰기 */
    while (n < MAX_STUDENTS && fgets(line, sizeof line, fp)) {
        Student *s = &arr[n];
        char g;
        char *p = strtok(line, ",\r\n");
        if (!p) continue;
        s->id = atoi(p);
        p = strtok(NULL, ",\r\n"); if (!p) continue;
        strncpy(s->name, p, NAME_LEN - 1); s->name[NAME_LEN - 1] = '\0';
        p = strtok(NULL, ",\r\n"); if (!p) continue;
        g = p[0]; s->gender = g;
        p = strtok(NULL, ",\r\n"); if (!p) continue; s->korean  = atoi(p);
        p = strtok(NULL, ",\r\n"); if (!p) continue; s->english = atoi(p);
        p = strtok(NULL, ",\r\n"); if (!p) continue; s->math    = atoi(p);
        s->total = s->korean + s->english + s->math;
        n++;
    }
    fclose(fp);
    return n;
}

/* ---------- 순차 탐색: 동명이인 전부 찾기 위해 끝까지 비교 ---------- */
static int sequential_search(Student *arr, int n, const char *key, int *found, int print) {
    int cnt = 0;
    for (int i = 0; i < n; i++)
        if (name_cmp(arr[i].name, key) == 0) {
            if (print) found[cnt] = i;
            cnt++;
        }
    return cnt;
}

/* ---------- 퀵 정렬 (이름 오름차순) ---------- */
static void swap(Student *a, Student *b) { Student t = *a; *a = *b; *b = t; }

static void quick_sort(Student *a, int lo, int hi) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        swap(&a[mid], &a[hi]);                       /* 가운데 원소를 피벗으로 */
        int i = lo;
        for (int j = lo; j < hi; j++)
            if (name_cmp(a[j].name, a[hi].name) < 0) swap(&a[i++], &a[j]);
        swap(&a[i], &a[hi]);
        /* 작은 쪽 재귀, 큰 쪽 반복 -> 재귀 깊이 O(log n) */
        if (i - lo < hi - i) { quick_sort(a, lo, i - 1); lo = i + 1; }
        else                 { quick_sort(a, i + 1, hi); hi = i - 1; }
    }
}

/* ---------- 이진 탐색: lower bound 후 동명이인 확인 ---------- */
static int binary_search(Student *arr, int n, const char *key, int *found, int print) {
    int lo = 0, hi = n - 1, first = -1, cnt = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int c = name_cmp(key, arr[mid].name);
        if (c == 0) { first = mid; hi = mid - 1; }   /* 가장 왼쪽 일치 위치 탐색 */
        else if (c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    if (first < 0) return 0;
    for (int i = first; i < n; i++) {                /* 동명이인 추가 확인 */
        if (name_cmp(key, arr[i].name) != 0) break;
        if (print) found[cnt] = i;
        cnt++;
    }
    return cnt;
}

static void print_student(const Student *s) {
    printf("ID      : %d\nName    : %s\nKorean  : %d\nEnglish : %d\nMath    : %d\nTotal   : %d\n\n",
           s->id, s->name, s->korean, s->english, s->math, s->total);
}

int main(int argc, char *argv[]) {
    static Student orig[MAX_STUDENTS], sorted[MAX_STUDENTS];
    static char (*pool)[NAME_LEN];
    static int found[MAX_STUDENTS];
    const char *path = argc > 1 ? argv[1] : "dataset_id_ascending__1___1_.csv";
    char query[NAME_LEN];
    int n = load_csv(path, orig);
    if (n <= 0) { printf("CSV 파일을 읽을 수 없습니다.\n"); return 1; }

    /* 1) 이름 검색 */
    if (argc > 2) strncpy(query, argv[2], NAME_LEN - 1), query[NAME_LEN - 1] = '\0';
    else { printf("Enter name to search: "); if (scanf("%63s", query) != 1) return 1; }

    memcpy(sorted, orig, sizeof(Student) * n);
    quick_sort(sorted, 0, n - 1);
    int c = binary_search(sorted, n, query, found, 1);
    printf("\nSearch Result (%d student%s found)\n", c, c == 1 ? "" : "s");
    if (c == 0) printf("No student named '%s'.\n\n", query);
    for (int i = 0; i < c; i++) print_student(&sorted[found[i]]);

    /* 2) 비교 실험: 검색 이름 목록은 고정, K가 커질 때 앞에서부터 늘려 사용 */
    int Ks[] = {1, 5, 10, 15, 17, 18, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000};
    int nK = sizeof Ks / sizeof Ks[0], maxK = Ks[nK - 1];
    pool = malloc((size_t)maxK * NAME_LEN);
    srand(2026);
    for (int i = 0; i < maxK; i++) {
        if (rand() % 2 == 0) strcpy(pool[i], orig[rand() % n].name);          /* 존재하는 이름 */
        else sprintf(pool[i], "Nobody%d", i);                                 /* 존재하지 않는 이름 */
    }

    cmp_count = 0;
    memcpy(sorted, orig, sizeof(Student) * n);
    quick_sort(sorted, 0, n - 1);
    long long qs_cost = cmp_count;

    printf("Records: %d, Quick Sort comparisons: %lld\n\nComparison Results\n\n", n, qs_cost);
    printf("%-8s%-18s%-18s%s\n", "K", "Sequential", "Quick + Binary", "Better");
    printf("--------------------------------------------------------\n");
    long long seq_total = 0, bin_search_total = 0;
    int prevK = 0;
    for (int t = 0; t < nK; t++) {
        for (int i = prevK; i < Ks[t]; i++) {                 /* 새 검색만 추가 */
            cmp_count = 0; int r1 = sequential_search(orig, n, pool[i], found, 0); seq_total += cmp_count;
            cmp_count = 0; int r2 = binary_search(sorted, n, pool[i], found, 0);   bin_search_total += cmp_count;
            if (r1 != r2) { printf("결과 불일치! %s\n", pool[i]); return 1; }
        }
        prevK = Ks[t];
        long long bin_total = qs_cost + bin_search_total;
        printf("%-8d%-18lld%-18lld%s\n", Ks[t], seq_total, bin_total, seq_total <= bin_total ? "Sequential" : "Binary");
    }
    free(pool);
    return 0;
}
