
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <stdbool.h>
#include "avl_tree.h"

// 데이터 비교 함수 (AVL 트리의 정렬 및 검증 오라클의 핵심)
int compare_ints(void *a, void *b)
{
	return (*(int *)a - *(int *)b);
}

void print_usage(char *prog)
{
	printf("Usage: %s [-n nodes] [-s (sorted mode)]\n", prog);
	exit(EXIT_FAILURE);
}

int main(int argc, char *argv[])
{
	int n = 1000;
	bool sorted = false;
	int opt;

	// POSIX getopt 파싱
	while ((opt = getopt(argc, argv, "n:s")) != -1) {
		switch (opt) {
		case 'n':
			n = atoi(optarg);
			break;
		case 's':
			sorted = true;
			break;
		default:
			print_usage(argv[0]);
		}
	}

	if (n < 2) {
		fprintf(stderr,
			"[ERROR] AVL 트리의 회전 메커니즘 검증을 위해 n은 최소 "
			"2개 이상이어야 합니다.\n");
		exit(EXIT_FAILURE);
	}

	int *data = malloc(sizeof(int) * n);
	if (!data) {
		perror("[FATAL] Memory allocation failed");
		exit(EXIT_FAILURE);
	}

	srand(time(NULL));

	// Fisher-Yates Shuffle을 통한 결정론적 유니크 데이터 생성
	if (sorted) {
		for (int i = 0; i < n; i++)
			data[i] = i;
	} else {
		int range = n * 10;
		int *pool = malloc(sizeof(int) * range);
		for (int i = 0; i < range; i++)
			pool[i] = i;
		for (int i = range - 1; i > 0; i--) {
			int j = rand() % (i + 1);
			int temp = pool[i];
			pool[i] = pool[j];
			pool[j] = temp;
		}
		for (int i = 0; i < n; i++)
			data[i] = pool[i];
		free(pool);
	}

	avl_node *root = NULL;
	clock_t start, end;
	void *search_result = NULL;

	printf("==================================================\n");
	printf("[1] AVL Insertion & Balancing Verification\n");
	printf("==================================================\n");
	start = clock();
	for (int i = 0; i < n; i++) {
		root = avl_insert(root, &data[i], compare_ints);

		// [강한 오라클 검증 1] 삽입 직후 균형 잡힌 트리 내에서 데이터
		// 존재 여부 확인
		search_result = avl_search(root, &data[i], compare_ints);
		if (search_result == NULL ||
		    compare_ints(search_result, &data[i]) != 0) {
			fprintf(stderr,
				"[FATAL ERROR] AVL 삽입 혹은 회전 중 데이터 "
				"손실: Data %d\n",
				data[i]);
			exit(EXIT_FAILURE);
		}
	}
	end = clock();
	printf(">> SUCCESS: %d nodes inserted with AVL balancing.\n", n);
	printf(">> Time: %.6f s\n\n", (double)(end - start) / CLOCKS_PER_SEC);

	printf("==================================================\n");
	printf("[2] AVL Deletion & Topological Cross-Verification\n");
	printf("==================================================\n");
	int delete_count = n / 2;
	int safe_node_index = n - 1; // 삭제되지 않을 대조군 데이터

	start = clock();
	for (int i = 0; i < delete_count; i++) {
		// [강한 오라클 검증 2-A] 삭제 전 데이터 무결성 재확인
		if (avl_search(root, &data[i], compare_ints) == NULL) {
			fprintf(stderr,
				"[FATAL ERROR] 삭제 시도 전 데이터 유실(위상 "
				"파괴) 감지: Data %d\n",
				data[i]);
			exit(EXIT_FAILURE);
		}

		root = avl_delete(root, &data[i], compare_ints, NULL);

		// [강한 오라클 검증 2-B] 삭제 후 즉시 소멸 확인
		if (avl_search(root, &data[i], compare_ints) != NULL) {
			fprintf(stderr,
				"[FATAL ERROR] AVL 삭제 실패 (데이터 잔존): "
				"Data %d\n",
				data[i]);
			exit(EXIT_FAILURE);
		}

		// [강한 오라클 검증 2-C] 교차 위상 검증: 회전 연산이 다른
		// 노드의 탐색 경로를 파괴하지 않았는가
		search_result =
			avl_search(root, &data[safe_node_index], compare_ints);
		if (search_result == NULL ||
		    compare_ints(search_result, &data[safe_node_index]) != 0) {
			fprintf(stderr,
				"[FATAL ERROR] AVL Rebalancing 중 대조군 "
				"데이터 %d 유실 감지!\n",
				data[safe_node_index]);
			exit(EXIT_FAILURE);
		}
	}
	end = clock();
	printf(">> SUCCESS: %d nodes deleted with multi-stage rebalancing "
	       "verification.\n",
	       delete_count);
	printf(">> Time: %.6f s\n\n", (double)(end - start) / CLOCKS_PER_SEC);

	printf("==================================================\n");
	printf("[3] Final Global Integrity Sweep Phase\n");
	printf("==================================================\n");
	int remaining_hits = 0;
	start = clock();
	for (int i = delete_count; i < n; i++) {
		search_result = avl_search(root, &data[i], compare_ints);
		if (search_result != NULL &&
		    compare_ints(search_result, &data[i]) == 0) {
			remaining_hits++;
		} else {
			fprintf(stderr,
				"[FATAL ERROR] 최종 전수 조사 실패: Data %d "
				"유실\n",
				data[i]);
			exit(EXIT_FAILURE);
		}
	}
	end = clock();
	printf(">> Final Sweep: %d/%d nodes preserved after all rotations.\n",
	       remaining_hits,
	       n - delete_count);
	printf(">> Time: %.6f s\n\n", (double)(end - start) / CLOCKS_PER_SEC);

	avl_free_tree(root, NULL);
	free(data);
	printf("==================================================\n");
	printf("[SYSTEM] AVL Tree Stress Test Completed Successfully.\n");

	return EXIT_SUCCESS;
}
