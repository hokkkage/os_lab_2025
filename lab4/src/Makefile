CC = gcc
CFLAGS = -Wall

all: parallel_min_max process_memory parallel_sum

parallel_min_max: parallel_min_max.c find_min_max.c utils.c find_min_max.h utils.h
	$(CC) $(CFLAGS) parallel_min_max.c find_min_max.c utils.c -o parallel_min_max

process_memory: process_memory.c
	$(CC) $(CFLAGS) process_memory.c -o process_memory

parallel_sum: parallel_sum.c sum.c sum.h utils.c utils.h
	$(CC) $(CFLAGS) -pthread parallel_sum.c sum.c utils.c -o parallel_sum

clean:
	rm -f parallel_min_max process_memory parallel_sum

.PHONY: all clean