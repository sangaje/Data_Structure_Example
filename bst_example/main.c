/**
 * @file main.c
 * @brief Fully Encapsulated Benchmarking Architecture for BST Variants
 * (Multi-N Scaling, Pre-sorted Random Data, Precision Timers, CSV
 * Serialization)
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>
#include "bst.h"
#include "avl_tree.h"

#define MAX_TEST_CASES 50

/* ========================================================================= *
 * [1] 통합 모듈 아키텍처
 * ========================================================================= */
typedef struct {
	const char *name;
	size_t node_size;

	void *(*insert)(void *root, void *data, int (*compare)(void *, void *));
	void *(*search)(void *root, void *data, int (*compare)(void *, void *));
	void *(*delete)(void *root,
			void *data,
			int (*compare)(void *, void *),
			void (*free_data)(void *));
	void (*free_tree)(void *root, void (*free_data)(void *));

	double total_time_insert;
	double total_time_search;
	double total_time_delete;
	size_t mem_bytes;
	bool validated;
} algo_module;

#define CAST_INS (void *(*)(void *, void *, int (*)(void *, void *)))
#define CAST_SCH (void *(*)(void *, void *, int (*)(void *, void *)))
#define CAST_DEL \
	(void *(*)(void *, void *, int (*)(void *, void *), void (*)(void *)))
#define CAST_FRE (void (*)(void *, void (*)(void *)))

algo_module MODULES[] = {{"BST (Unbalanced)",
			  sizeof(bst_node),
			  CAST_INS bst_insert,
			  CAST_SCH bst_search,
			  CAST_DEL bst_delete,
			  CAST_FRE bst_free_tree,
			  0,
			  0,
			  0,
			  0,
			  false},
			 {"AVL (Self-Balanced)",
			  sizeof(avl_node),
			  CAST_INS avl_insert,
			  CAST_SCH avl_search,
			  CAST_DEL avl_delete,
			  CAST_FRE avl_free_tree,
			  0,
			  0,
			  0,
			  0,
			  false}};
const int NUM_MODULES = sizeof(MODULES) / sizeof(MODULES[0]);

/* ========================================================================= *
 * [2] 벤치마크 유틸리티
 * ========================================================================= */
int compare_ints(const void *a, const void *b)
{
	return (*(int *)a - *(int *)b);
}

int tree_compare(void *a, void *b)
{
	return (*(int *)a - *(int *)b);
}

void print_progress(
	int it, int total_it, int current, int total, const char *step_name)
{
	if (current % (total / 100 + 1) != 0 && current != total)
		return;
	float pct = (float)current / total * 100.0f;
	printf("\r [It %d/%d | %-20s] %3.0f%% [", it, total_it, step_name, pct);
	int pos = (int)(pct / 5.0f);
	for (int i = 0; i < 20; i++)
		putchar((i < pos) ? '=' : (i == pos ? '>' : ' '));
	printf("]");
	fflush(stdout);
	if (current == total)
		printf("\n");
}

void print_usage(char *prog)
{
	printf("Usage: %s [-n n1,n2,n3...] [-m insert_mult] [-q query_mult] "
	       "[-i iterations] [-s (sorted)]\n",
	       prog);
	exit(EXIT_FAILURE);
}

/* ========================================================================= *
 * [3] 메인 벤치마크 엔진 (Multi-Scale & CSV Serialization)
 * ========================================================================= */
int main(int argc, char *argv[])
{
	int n_values[MAX_TEST_CASES];
	int num_n_values = 0;

	int i_mult = 1, q_mult = 10, iterations = 3;
	bool sorted = false;
	int opt;

	// 디폴트 N 값 설정 (옵션이 주어지지 않았을 경우)
	n_values[0] = 10000;
	num_n_values = 1;

	while ((opt = getopt(argc, argv, "n:m:q:i:s")) != -1) {
		switch (opt) {
		case 'n': {
			num_n_values = 0;
			char *token = strtok(optarg, ",");
			while (token != NULL && num_n_values < MAX_TEST_CASES) {
				n_values[num_n_values++] = atoi(token);
				token = strtok(NULL, ",");
			}
			break;
		}
		case 'm':
			i_mult = atoi(optarg);
			break;
		case 'q':
			q_mult = atoi(optarg);
			break;
		case 'i':
			iterations = atoi(optarg);
			break;
		case 's':
			sorted = true;
			break;
		default:
			print_usage(argv[0]);
		}
	}

	printf("==============================================================="
	       "===========\n");
	printf(" Multi-Scale Benchmark Framework | %d Test Cases | Iters: %d\n",
	       num_n_values,
	       iterations);
	printf("==============================================================="
	       "===========\n");

	// CSV 파일 오픈 및 헤더 작성
	const char *csv_filename = "benchmark_results.csv";
	FILE *csv_file = fopen(csv_filename, "w");
	if (!csv_file) {
		perror("Failed to open CSV file for writing");
		exit(EXIT_FAILURE);
	}
	fprintf(csv_file,
		"N_Total,Queries,Architecture,Avg_Insert_sec,Avg_Search_sec,"
		"Avg_Delete_sec,Memory_MB,Validated\n");

	// 루트 포인터 배열 (항상 NUM_MODULES 크기 유지)
	void **roots = calloc(NUM_MODULES, sizeof(void *));

	// [아우터 루프] 다양한 N 값에 대하여 순차적으로 벤치마크 수행
	for (int test_idx = 0; test_idx < num_n_values; test_idx++) {
		int base_n = n_values[test_idx];
		int total_n = base_n * i_mult;
		int total_q = total_n * q_mult;
		int del_count = total_n / 2;

		printf("\n#####################################################"
		       "#####################\n");
		printf(" [TEST CASE %d/%d] TARGET N = %d (Total Nodes: %d, "
		       "Queries: %d)\n",
		       test_idx + 1,
		       num_n_values,
		       base_n,
		       total_n,
		       total_q);
		printf("#######################################################"
		       "###################\n");

		// 각 N 테스트마다 성능 지표 초기화 (Context Reset)
		for (int d = 0; d < NUM_MODULES; d++) {
			MODULES[d].total_time_insert = 0.0;
			MODULES[d].total_time_search = 0.0;
			MODULES[d].total_time_delete = 0.0;
			MODULES[d].validated = false;
		}

		// 1. 유니크 데이터 생성 및 사전 정렬(-s) 처리 (N 크기에 맞게
		// 동적 할당)
		int *pool = malloc(sizeof(int) * total_n * 5);
		int *data = malloc(sizeof(int) * total_n);
		if (!pool || !data) {
			perror("malloc");
			exit(1);
		}
		for (int i = 0; i < total_n * 5; i++)
			pool[i] = i;

		srand((unsigned int)time(NULL) +
		      test_idx); // 난수 시드에 인덱스 추가하여 독립성 보장
		for (int i = (total_n * 5) - 1; i > 0; i--) {
			int j = rand() % (i + 1);
			int temp = pool[i];
			pool[i] = pool[j];
			pool[j] = temp;
		}
		for (int i = 0; i < total_n; i++)
			data[i] = pool[i];
		free(pool);

		if (sorted) {
			qsort(data, total_n, sizeof(int), compare_ints);
			printf(" [*] Pre-Sorting Complete: Dataset is strictly "
			       "ordered.\n");
		}

		clock_t start, end;

		// [이너 루프] 지정된 반복 횟수만큼 동일 N 테스트 수행
		for (int it = 1; it <= iterations; it++) {
			printf("\n>>> Iteration %d starting...\n", it);

			// Phase 1: 일괄 삽입
			for (int d = 0; d < NUM_MODULES; d++) {
				char label[64];
				MODULES[d].mem_bytes =
					total_n * MODULES[d].node_size;
				snprintf(label,
					 sizeof(label),
					 "%s Insert",
					 MODULES[d].name);

				start = clock();
				for (int i = 0; i < total_n; i++) {
					roots[d] =
						MODULES[d].insert(roots[d],
								  &data[i],
								  tree_compare);
					print_progress(it,
						       iterations,
						       i + 1,
						       total_n,
						       label);
				}
				end = clock();
				MODULES[d].total_time_insert +=
					(double)(end - start) / CLOCKS_PER_SEC;

				// 무결성 검증 (Untimed)
				for (int i = 0; i < total_n; i++) {
					if (MODULES[d].search(roots[d],
							      &data[i],
							      tree_compare) ==
					    NULL) {
						fprintf(stderr,
							"\n[FATAL] %s Insert "
							"Validation Failed\n",
							MODULES[d].name);
						exit(EXIT_FAILURE);
					}
				}
			}

			// Phase 2: 일괄 탐색
			for (int d = 0; d < NUM_MODULES; d++) {
				char label[64];
				snprintf(label,
					 sizeof(label),
					 "%s Search",
					 MODULES[d].name);

				start = clock();
				for (int i = 0; i < total_q; i++) {
					int target = data[rand() % total_n];
					MODULES[d].search(roots[d],
							  &target,
							  tree_compare);
					print_progress(it,
						       iterations,
						       i + 1,
						       total_q,
						       label);
				}
				end = clock();
				MODULES[d].total_time_search +=
					(double)(end - start) / CLOCKS_PER_SEC;
			}

			// Phase 3: 일괄 삭제
			for (int d = 0; d < NUM_MODULES; d++) {
				char label[64];
				snprintf(label,
					 sizeof(label),
					 "%s Delete",
					 MODULES[d].name);

				start = clock();
				for (int i = 0; i < del_count; i++) {
					roots[d] =
						MODULES[d].delete(roots[d],
								  &data[i],
								  tree_compare,
								  NULL);
					print_progress(it,
						       iterations,
						       i + 1,
						       del_count,
						       label);
				}
				end = clock();
				MODULES[d].total_time_delete +=
					(double)(end - start) / CLOCKS_PER_SEC;

				// 무결성 검증 (Untimed)
				for (int i = 0; i < del_count; i++) {
					if (MODULES[d].search(roots[d],
							      &data[i],
							      tree_compare) !=
					    NULL) {
						fprintf(stderr,
							"\n[FATAL] %s Delete "
							"Failed (Ghost Node)\n",
							MODULES[d].name);
						exit(EXIT_FAILURE);
					}
				}
				MODULES[d].validated = true;
			}

			// Phase 4: 메모리 초기화
			for (int d = 0; d < NUM_MODULES; d++) {
				MODULES[d].free_tree(roots[d], NULL);
				roots[d] = NULL;
			}
		}

		// N 하나에 대한 통합 성능 분석 리포트 터미널 출력
		printf("\n====================================================="
		       "====================================\n");
		printf("| %-20s | %-12s | %-12s | %-12s | %-10s | %-5s |\n",
		       "Architecture",
		       "Avg Ins(s)",
		       "Avg Sch(s)",
		       "Avg Del(s)",
		       "Memory(MB)",
		       "Valid");
		printf("======================================================="
		       "==================================\n");
		for (int d = 0; d < NUM_MODULES; d++) {
			double avg_ins =
				MODULES[d].total_time_insert / iterations;
			double avg_sch =
				MODULES[d].total_time_search / iterations;
			double avg_del =
				MODULES[d].total_time_delete / iterations;
			double mem_mb = (double)MODULES[d].mem_bytes / 1048576;

			printf("| %-20s | %12.6f | %12.6f | %12.6f | %10.2f | "
			       "%-5s |\n",
			       MODULES[d].name,
			       avg_ins,
			       avg_sch,
			       avg_del,
			       mem_mb,
			       MODULES[d].validated ? "PASS" : "FAIL");

			// [핵심] N에 대한 벤치마크 결과를 CSV 파일로 영속화
			// (Serialization)
			fprintf(csv_file,
				"%d,%d,%s,%.6f,%.6f,%.6f,%.2f,%s\n",
				total_n,
				total_q,
				MODULES[d].name,
				avg_ins,
				avg_sch,
				avg_del,
				mem_mb,
				MODULES[d].validated ? "TRUE" : "FALSE");
		}
		printf("======================================================="
		       "==================================\n");

		// 다음 루프를 위해 현재 N의 데이터 해제
		free(data);
	}

	// 벤치마크 완전 종료 및 자원 해제
	fclose(csv_file);
	free(roots);
	printf("\n [*] All benchmarks completed successfully.\n");
	printf(" [*] Results have been serialized to '%s' for downstream "
	       "plotting and analysis.\n\n",
	       csv_filename);

	return 0;
}
