#ifndef SEARCH_H
#define SEARCH_H

#define MAX_STUDENTS 40000
#define MAX_NAME_LEN 50

// 학생 구조체 정의
typedef struct
{
    int id;
    char name[MAX_NAME_LEN];
    char gender[5];
    int korean;
    int english;
    int math;
    int total;
} Student;

// 색인표 항목 구조체 정의
typedef struct
{
    int max_total;
    int start_idx;
    int end_idx;
} IndexEntry;

// 글로벌 데이터 배열 (정의는 search.c)
extern Student students[MAX_STUDENTS];
extern int student_count;

// 1. CSV 데이터 읽기 및 총점 정렬
int load_and_prepare_data(const char *filename);

// 2, 3. 이진 탐색 / 보간 탐색 (중복 키 스캔 포함, 첫 위치와 학생 수 반환)
typedef struct { int first, count; } Matches;
Matches binary_search_all(int target, int *comp_count);
Matches interpolation_search_all(int target, int *comp_count);

// 4, 5. 색인표 생성 / 색인 탐색
IndexEntry *build_index_table(int m, int *table_size);
Matches indexed_search_all(IndexEntry *table, int table_size, int target, int *comp_count);

#endif
