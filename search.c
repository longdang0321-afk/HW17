#include <stdio.h>
#include <stdlib.h>
#include "search.h"

Student students[MAX_STUDENTS];
int student_count = 0;

// qsort용 비교 함수 (총점 기준 오름차순 정렬)
static int compare_students(const void *a, const void *b)
{
    Student *s1 = (Student *)a;
    Student *s2 = (Student *)b;
    return s1->total - s2->total;
}

// 1. CSV 데이터 읽기 및 총점 정렬
int load_and_prepare_data(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (!fp)
    {
        printf("Error: CSV 파일을 열 수 없습니다. (%s)\n", filename);
        return 0;
    }

    char line[256];
    student_count = 0;
    if (!fgets(line, sizeof line, fp)) { fclose(fp); return 0; }
    while (fgets(line, sizeof line, fp))
    {
        Student s;
        if (student_count >= MAX_STUDENTS ||
            sscanf(line, "%d,%49[^,],%4[^,],%d,%d,%d", &s.id, s.name,
                   s.gender, &s.korean, &s.english, &s.math) != 6 ||
            s.korean < 0 || s.korean > 100 || s.english < 0 ||
            s.english > 100 || s.math < 0 || s.math > 100)
        {
            fclose(fp);
            return 0;
        }
        s.total = s.korean + s.english + s.math;
        students[student_count++] = s;
    }
    if (ferror(fp) || student_count == 0) { fclose(fp); return 0; }
    fclose(fp);

    // 총점 기준 오름차순 정렬
    qsort(students, student_count, sizeof(Student), compare_students);
    return 1;
}

/* 두 점수의 대소 관계 확인을 1회로 센다. */
static int compare(int score, int key, int *count)
{
    ++*count;
    return (score > key) - (score < key);
}

static Matches count_matches(int pos, int key, int *count)
{
    int left = pos, right = pos;
    while (left > 0 && compare(students[left-1].total, key, count) == 0)
        --left;
    while (right+1 < student_count && compare(students[right+1].total, key, count) == 0)
        ++right;
    return (Matches){left, right-left+1};
}

Matches binary_search_all(int key, int *count)
{
    int low = 0, high = student_count-1;
    *count = 0;
    while (low <= high) {
        int mid = low + (high-low)/2;
        int order = compare(students[mid].total, key, count);
        if (order == 0) return count_matches(mid, key, count);
        if (order < 0) low = mid+1;
        else high = mid-1;
    }
    return (Matches){-1, 0};
}

Matches interpolation_search_all(int key, int *count)
{
    int low = 0, high = student_count-1;
    *count = 0;
    while (low <= high) {
        int a = students[low].total, b = students[high].total;
        int order = compare(key, a, count);
        if (order == 0) return count_matches(low, key, count);
        if (order < 0 || compare(key, b, count) > 0) break;
        /* a < key <= b 이므로 분모가 양수이다. */
        int pos = low + (long long)(key-a)*(high-low)/(b-a);
        order = compare(students[pos].total, key, count);
        if (order == 0) return count_matches(pos, key, count);
        if (order < 0) low = pos+1;
        else high = pos-1;
    }
    return (Matches){-1, 0};
}

IndexEntry *build_index_table(int m, int *table_size)
{
    *table_size = 0;
    if (m < 1 || m > student_count) return NULL;
    IndexEntry *table = malloc(sizeof(*table) * m);
    if (!table) return NULL;
    for (int i = 0; i < m; ++i) {
        table[i].start_idx = (long long)i * student_count / m;
        table[i].end_idx = (long long)(i+1) * student_count / m - 1;
        table[i].max_total = students[table[i].end_idx].total;
    }
    *table_size = m;
    return table;
}

Matches indexed_search_all(IndexEntry *table, int m, int key, int *count)
{
    *count = 0;
    int block = 0;
    Matches matches = {-1, 0};
    while (block < m && compare(table[block].max_total, key, count) < 0)
        ++block;
    if (block == m) return matches;
    /* 중복 총점이 다음 구간까지 이어질 수 있다. */
    for (int i = table[block].start_idx; i < student_count; ++i) {
        int order = compare(students[i].total, key, count);
        if (order > 0) break;
        if (order == 0) {
            if (matches.count == 0) matches.first = i;
            ++matches.count;
        }
    }
    return matches;
}
