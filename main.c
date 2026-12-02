#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "search.h"

#define NUM_TRIALS 500

int main(void)
{
    const char *filename = "dataset_id_ascending (1).csv";
    if (!load_and_prepare_data(filename))
    {
        return 1;
    }



    // 검색 키 집합 생성 (점수 표본 47개 + 추가 실패 키 14개)
    int test_keys[64];
    int num_keys = 0;

    // 10점부터 286점까지 6점 간격으로 선택
    for (int i = 10; i <= 286; i += 6)
    {
        test_keys[num_keys++] = i;
    }
    // 실패 테스트 키 (범위 미만, 범위 초과, 음수 등)
    int fail_keys[] = {-10, 0, 1, 2, 3, 4, 296, 297, 300, 310, 350, 400, 500, 600};
    for (int i = 0; i < 14; i++)
    {
        test_keys[num_keys++] = fail_keys[i];
    }

    // -------------------------------------------------------------
    // Experiment 1: Binary Search vs Interpolation Search
    // -------------------------------------------------------------
    long long total_bs_comp = 0, total_is_comp = 0;
    clock_t start_t, end_t;

    // Binary Search Benchmarking
    start_t = clock();
    for (int trial = 0; trial < NUM_TRIALS; trial++)
    {
        for (int k = 0; k < num_keys; k++)
        {
            int comp = 0;
            binary_search_all(test_keys[k], &comp);
            total_bs_comp += comp;
        }
    }
    end_t = clock();
    double avg_bs_time = ((double)(end_t - start_t) / CLOCKS_PER_SEC / (NUM_TRIALS * num_keys)) * 1000.0;
    double avg_bs_comp = (double)total_bs_comp / (NUM_TRIALS * num_keys);

    // Interpolation Search Benchmarking
    start_t = clock();
    for (int trial = 0; trial < NUM_TRIALS; trial++)
    {
        for (int k = 0; k < num_keys; k++)
        {
            int comp = 0;
            interpolation_search_all(test_keys[k], &comp);
            total_is_comp += comp;
        }
    }
    end_t = clock();
    double avg_is_time = ((double)(end_t - start_t) / CLOCKS_PER_SEC / (NUM_TRIALS * num_keys)) * 1000.0;
    double avg_is_comp = (double)total_is_comp / (NUM_TRIALS * num_keys);

    printf("[Experiment 1]\n");
    printf("%-22s %-18s %-15s\n", "Method", "Avg.Comparisons", "Avg.Time (ms)");
    printf("-------------------------------------------------------------------\n");
    printf("%-22s %-18.2f %-15.6f\n", "Binary Search", avg_bs_comp, avg_bs_time);
    printf("%-22s %-18.2f %-15.6f\n\n", "Interpolation Search", avg_is_comp, avg_is_time);

    // -------------------------------------------------------------
    // Experiment 2: Indexed Search (m 변화에 따른 테스트)
    // -------------------------------------------------------------
    int m_values[] = {5, 10, 20, 50, 100, 180, 200, 300, 500, 1000};
    int num_m = sizeof(m_values) / sizeof(m_values[0]);

    printf("[Experiment 2]\n");
    printf("%-18s %-18s %-15s\n", "Index Size (m)", "Avg.Comparisons", "Avg.Time (ms)");
    printf("-------------------------------------------------------------------\n");

    double build_ms[sizeof(m_values)/sizeof(m_values[0])];
    int best_m = m_values[0];
    double min_comp = 1e9;

    for (int i = 0; i < num_m; i++)
    {
        int m = m_values[i];
        int table_size = 0;

        // 색인표 생성 (비용 측정 시 검색시간에서 제외)
        if (m > student_count) continue;
        IndexEntry *samples[NUM_TRIALS];
        start_t = clock();
        for (int r = 0; r < NUM_TRIALS; ++r) {
            samples[r] = build_index_table(m, &table_size);
            if (!samples[r]) return 1;
        }
        build_ms[i] = (clock()-start_t)*1000.0/CLOCKS_PER_SEC/NUM_TRIALS;
        for (int r = 0; r < NUM_TRIALS; ++r) free(samples[r]);
        IndexEntry *table = build_index_table(m, &table_size);
        if (!table) return 1;

        long long total_idx_comp = 0;
        start_t = clock();
        for (int trial = 0; trial < NUM_TRIALS; trial++)
        {
            for (int k = 0; k < num_keys; k++)
            {
                int comp = 0;
                indexed_search_all(table, table_size, test_keys[k], &comp);
                total_idx_comp += comp;
            }
        }
        end_t = clock();

        double avg_idx_time = ((double)(end_t - start_t) / CLOCKS_PER_SEC / (NUM_TRIALS * num_keys)) * 1000.0;
        double avg_idx_comp = (double)total_idx_comp / (NUM_TRIALS * num_keys);

        printf("%-18d %-18.2f %-15.6f\n", m, avg_idx_comp, avg_idx_time);

        if (avg_idx_comp < min_comp)
        {
            min_comp = avg_idx_comp;
            best_m = m;
        }

        free(table);
    }

    printf("\nBest Index Size : %d\n", best_m);

    puts("Index creation, average ms:");
    for (int i = 0; i < num_m; ++i)
        if (m_values[i] <= student_count)
            printf("m = %4d   %.6f\n", m_values[i], build_ms[i]);
    return 0;
}
