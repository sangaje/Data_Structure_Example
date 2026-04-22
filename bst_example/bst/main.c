#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <stdbool.h>
#include "bst.h"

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
		fprintf(stderr, "[ERROR] n must be >= 2\n");
		exit(EXIT_FAILURE);
	}

	int *data = malloc(sizeof(int) * n);
	if (!data) {
		perror("[FATAL] Memory allocation failed");
		exit(EXIT_FAILURE);
	}

	srand(time(NULL));

	// Fisher-Yates Shuffle을 이용한 유니크 데이터 생성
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

	bst_node *root = NULL;
	clock_t start, end;
	void *search_result = NULL;

	printf("==================================================\n");
	printf("[1] Insertion & Payload Equivalence Verification\n");
	printf("==================================================\n");
	start = clock();
	for (int i = 0; i < n; i++) {
		root = bst_insert(root, &data[i], compare_ints);
		search_result = bst_search(root, &data[i], compare_ints);
		if (search_result == NULL ||
		    compare_ints(search_result, &data[i]) != 0) {
			fprintf(stderr,
				"[FATAL ERROR] Insertion failed at index %d\n",
				i);
			exit(EXIT_FAILURE);
		}
	}
	end = clock();
	// [수정] 변수를 실제로 사용하여 경고 해소
	printf(">> SUCCESS: %d nodes inserted uniquely.\n", n);
	printf(">> Time: %.6f s\n\n", (double)(end - start) / CLOCKS_PER_SEC);

	printf("==================================================\n");
	printf("[2] Deletion & Topological Cross-Verification\n");
	printf("==================================================\n");
	int delete_count = n / 2;
	int safe_node_index = n - 1;

	start = clock();
	for (int i = 0; i < delete_count; i++) {
		if (bst_search(root, &data[i], compare_ints) == NULL) {
			fprintf(stderr,
				"[FATAL ERROR] Data loss before deletion: %d\n",
				data[i]);
			exit(EXIT_FAILURE);
		}
		root = bst_delete(root, &data[i], compare_ints, NULL);
		if (bst_search(root, &data[i], compare_ints) != NULL) {
			fprintf(stderr,
				"[FATAL ERROR] Deletion failed: %d\n",
				data[i]);
			exit(EXIT_FAILURE);
		}
		if (bst_search(root, &data[safe_node_index], compare_ints) ==
		    NULL) {
			fprintf(stderr,
				"[FATAL ERROR] Severance detected during "
				"deletion of %d\n",
				data[i]);
			exit(EXIT_FAILURE);
		}
	}
	end = clock();
	printf(">> SUCCESS: %d nodes deleted with unique verification.\n",
	       delete_count);
	printf(">> Time: %.6f s\n\n", (double)(end - start) / CLOCKS_PER_SEC);

	printf("==================================================\n");
	printf("[3] Final Integrity Sweep Phase\n");
	printf("==================================================\n");
	int remaining_hits = 0;
	start = clock();
	for (int i = delete_count; i < n; i++) {
		if (bst_search(root, &data[i], compare_ints) != NULL)
			remaining_hits++;
	}
	end = clock();
	printf(">> Final Sweep: %d/%d nodes preserved.\n",
	       remaining_hits,
	       n - delete_count);
	printf(">> Time: %.6f s\n\n", (double)(end - start) / CLOCKS_PER_SEC);

	bst_free_tree(root, NULL);
	free(data);
	return EXIT_SUCCESS;
}
