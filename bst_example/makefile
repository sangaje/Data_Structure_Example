##
# Refactored Top-Level Makefile v0.3
# @version 0.3
##

# Explicit subdirectory definitions
SUBDIRS = avl_tree bst

# Mandatory Protocol: Explicit physical paths to the static archives
STATIC_LIBS = avl_tree/libavl_tree.a bst/libbst.a

# Source and Object definitions
SRCS = main.c
OBJS = $(SRCS:.c=.o)
EXEC = benchmark

# Compiler parameters and Header lookup paths
CC = gcc
# Strict Compliance Required:
# 1. -D_POSIX_C_SOURCE=200809L: getopt 및 optarg 가시성 확보
# 2. -std=c11: ISO C11 표준 준수
CFLAGS = -Wall -Wextra -std=c11 -O3 -D_POSIX_C_SOURCE=200809L
INCLUDES = -Iavl_tree -Ibst

# .PHONY prevents conflicts with physical files
.PHONY: all clean $(SUBDIRS)

all: $(EXEC)

# The executable relies on both the object file and the physical static libraries
# Strict Compliance Required: STATIC_LIBS는 항상 OBJS 뒤에 배치하여 링커의 심볼 해결 보장
$(EXEC): $(OBJS) $(STATIC_LIBS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(STATIC_LIBS)

# Compilation rule injected with the $(INCLUDES) variable
%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Delegate the creation of the static libraries to the subdirectory .PHONY targets
avl_tree/libavl_tree.a: avl_tree
bst/libbst.a: bst

# Parallel-safe sub-make execution
$(SUBDIRS):
	$(MAKE) -C $@

# Clean routine must also traverse subdirectories
clean:
	rm -f $(OBJS) $(EXEC)
	@for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir clean; \
	done
# end
