#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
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
    // 헤더 라인 스킵
    fgets(line, sizeof(line), fp);

    while (fgets(line, sizeof(line), fp))
    {
        Student s;
        char *token = strtok(line, ",");
        if (!token)
            continue;
        s.id = atoi(token);

        token = strtok(NULL, ",");
        if (token)
            strncpy(s.name, token, MAX_NAME_LEN);

        token = strtok(NULL, ",");
        if (token)
            strncpy(s.gender, token, 5);

        token = strtok(NULL, ",");
        if (token)
            s.korean = atoi(token);

        token = strtok(NULL, ",");
        if (token)
            s.english = atoi(token);

        token = strtok(NULL, ",");
        if (token)
            s.math = atoi(token);

        s.total = s.korean + s.english + s.math;
        students[student_count++] = s;
    }

    fclose(fp);

    // 총점 기준 오름차순 정렬
    qsort(students, student_count, sizeof(Student), compare_students);
    return 1;
}

// 2. 이진 탐색 (Binary Search) - 중복 키 스캔 포함
int binary_search_all(int target, int *comp_count)
{
    int low = 0, high = student_count - 1;
    int found_idx = -1;
    *comp_count = 0;

    while (low <= high)
    {
        int mid = low + (high - low) / 2;
        (*comp_count)++;
        if (students[mid].total == target)
        {
            found_idx = mid;
            break;
        }
        else if (students[mid].total < target)
        {
            (*comp_count)++;
            low = mid + 1;
        }
        else
        {
            (*comp_count)++;
            high = mid - 1;
        }
    }

    int match_count = 0;
    if (found_idx != -1)
    {
        // 좌측 동일 값 스캔
        int l = found_idx;
        while (l >= 0 && students[l].total == target)
        {
            (*comp_count)++;
            match_count++;
            l--;
        }
        if (l >= 0)
            (*comp_count)++;

        // 우측 동일 값 스캔
        int r = found_idx + 1;
        while (r < student_count && students[r].total == target)
        {
            (*comp_count)++;
            match_count++;
            r++;
        }
        if (r < student_count)
            (*comp_count)++;
    }

    return match_count;
}

// 3. 보간 탐색 (Interpolation Search) - 중복 키 스캔 포함
int interpolation_search_all(int target, int *comp_count)
{
    int low = 0, high = student_count - 1;
    int found_idx = -1;
    *comp_count = 0;

    while (low <= high && target >= students[low].total && target <= students[high].total)
    {
        *comp_count += 2; // 범위 체크 2회

        if (students[high].total == students[low].total)
        {
            (*comp_count)++;
            if (students[low].total == target)
            {
                found_idx = low;
            }
            break;
        }

        // 보간 탐색 위치 계산 공식
        int pos = low + (int)(((double)(high - low) / (students[high].total - students[low].total)) * (target - students[low].total));

        if (pos < low || pos > high)
            break;

        (*comp_count)++;
        if (students[pos].total == target)
        {
            found_idx = pos;
            break;
        }
        else if (students[pos].total < target)
        {
            (*comp_count)++;
            low = pos + 1;
        }
        else
        {
            (*comp_count)++;
            high = pos - 1;
        }
    }

    int match_count = 0;
    if (found_idx != -1)
    {
        int l = found_idx;
        while (l >= 0 && students[l].total == target)
        {
            (*comp_count)++;
            match_count++;
            l--;
        }
        if (l >= 0)
            (*comp_count)++;

        int r = found_idx + 1;
        while (r < student_count && students[r].total == target)
        {
            (*comp_count)++;
            match_count++;
            r++;
        }
        if (r < student_count)
            (*comp_count)++;
    }

    return match_count;
}

// 4. 색인표 생성 함수 (비용 측정 별도 분리)
IndexEntry *build_index_table(int m, int *table_size)
{
    int block_size = (int)ceil((double)student_count / m);
    IndexEntry *table = (IndexEntry *)malloc(sizeof(IndexEntry) * m);

    int count = 0;
    for (int i = 0; i < m; i++)
    {
        int start = i * block_size;
        if (start >= student_count)
            break;
        int end = (i + 1) * block_size - 1;
        if (end >= student_count)
            end = student_count - 1;

        table[count].start_idx = start;
        table[count].end_idx = end;
        table[count].max_total = students[end].total;
        count++;
    }
    *table_size = count;
    return table;
}

// 5. 색인 탐색 (Indexed Search)
int indexed_search_all(IndexEntry *table, int table_size, int target, int *comp_count)
{
    *comp_count = 0;
    int target_block_start = -1, target_block_end = -1;

    // 1단계: 색인표 순차 탐색
    for (int i = 0; i < table_size; i++)
    {
        (*comp_count)++;
        if (target <= table[i].max_total)
        {
            target_block_start = table[i].start_idx;
            target_block_end = table[i].end_idx;
            break;
        }
    }

    if (target_block_start == -1)
        return 0; // 해당 구간 없음

    // 2단계: 구간 내부 순차 탐색
    int match_count = 0;
    for (int i = target_block_start; i <= target_block_end; i++)
    {
        (*comp_count)++;
        if (students[i].total == target)
        {
            match_count++;
        }
        else if (students[i].total > target)
        {
            break; // 정렬 데이터이므로 조기 종료
        }
    }

    return match_count;
}
