##
# Makefile for AVL Tree Library and Stress Test
#
# @file makefile
# @version 0.3

# [1] Compiler Settings
# Strict Compliance Required: Debug 모드(-g3) 및 최적화 해제(-O0) 적용
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O3 -g3

# [2] Artifact Naming
# 라이브러리 및 실행 파일 이름 정의
LIB = libavl_tree.a
TEST_BIN = avl_test

# [3] Source and Object Definitions
# SRCS: 라이브러리 소스, TEST_SRCS: 테스트 메인 소스
SRCS = avl_tree.c
HEADERS = avl_tree.h
OBJS = $(SRCS:.c=.o)
TEST_SRCS = main.c

# [4] Phony Targets
.PHONY: all clean test

# [5] Build Rules
# 'all' 타겟은 라이브러리와 테스트 바이너리를 모두 생성함
all: $(LIB) $(TEST_BIN)

# 정적 라이브러리(Static Library) 생성
$(LIB): $(OBJS)
	ar rcs $@ $^

# 테스트 바이너리 생성 (main.c + libavl_tree.a 링크)
$(TEST_BIN): $(TEST_SRCS) $(LIB)
	$(CC) $(CFLAGS) $< -L. -lavl_tree -o $@

# 개별 오브젝트 파일 컴파일 (헤더 의존성 포함)
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# [6] Maintenance
# 생성된 오브젝트 파일 및 바이너리 삭제
clean:
	rm -f $(OBJS) $(LIB) $(TEST_BIN)

# [7] Execution
# 빌드 후 즉시 테스트 실행 (기본값: n=1000)
test: $(TEST_BIN)
	./$(TEST_BIN) -n 1000
# end
