.PHNOY: latest test gdb run

NAME = eval
SRCS = eval.c
OBJS = $(SRCS:%.c=%.o)

CC = gcc
CFLAGS = -Wall -Wextra

WORK_DIR = $(shell pwd)

BINARY = $(WORK_DIR)/$(NAME)

EVAL_EXEC = $(BINARY) $(ARGS)

%.o: %.c latest
	@echo + CC $<
	@$(CC) -c $(CFLAGS) -o $@ $<

$(NAME): $(OBJS)
	@echo + LD $@
	@$(CC) -o $@ $^

run: $(NAME)
	$(EVAL_EXEC)

gdb: $(NAME)
	gdb --args $(EVAL_EXEC)

test: $(NAME)
	bats ./test-1.bats

clean:
	@git clean -fdx

latest:
