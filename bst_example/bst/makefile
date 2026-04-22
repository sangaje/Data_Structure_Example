##
# Sub directory Makefile for Binary Search Tree Library
#
# @file
# Mandatory Protocol: Compiler & Flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O3 -g3 -D_POSIX_C_SOURCE=200809L -g

# Artifacts
LIB = libbst.a
TARGET = bst_test

# Source Definitions
LIB_SRCS = bst.c
LIB_OBJS = $(LIB_SRCS:.c=.o)
DEBUG_FILES = $(LIB_SRCS:.c=.d)
TEST_SRCS = main.c

.PHONY: all clean

all: $(TARGET)

# 정적 라이브러리 생성
$(LIB): $(LIB_OBJS)
	ar rcs $@ $^

# 테스트 실행 파일 링크
$(TARGET): $(LIB) $(TEST_SRCS)
	$(CC) $(CFLAGS) -o $@ $(TEST_SRCS) -L. -lbst

# 개별 오브젝트 컴파일
%.o: %.c bst.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(LIB) $(TARGET) $(LIB_OBJS) $(DEBUG_FILES)
