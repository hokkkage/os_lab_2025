#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

#include "utils.h"
#include "sum.h"

struct SumArgs {
    int *array;
    int begin;
    int end;
};

// Вычисление суммы выделенного участка массива через отдельную библиотеку.
int Sum(const struct SumArgs *args) {
    int sum = 0;

    struct SumArgs local_args = *args;

    sum = SumArray(local_args.array, local_args.begin, local_args.end);

    return sum;
}

// Выполнение вычисления в отдельном потоке.
void *ThreadSum(void *args) {
    struct SumArgs *sum_args = (struct SumArgs *)args;
    return (void *)(size_t)Sum(sum_args);
}

int main(int argc, char **argv) {
    /*
     * Получение количества потоков, размера массива
     * и seed из аргументов командной строки.
     */
    uint32_t threads_num = 0;
    uint32_t array_size = 0;
    uint32_t seed = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--threads_num") == 0 && i + 1 < argc) {
            threads_num = atoi(argv[i + 1]);
        }

        if (strcmp(argv[i], "--array_size") == 0 && i + 1 < argc) {
            array_size = atoi(argv[i + 1]);
        }

        if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            seed = atoi(argv[i + 1]);
        }
    }

    if (threads_num == 0 || array_size == 0) {
        printf("Error: invalid arguments!\n");
        return 1;
    }

    // Выделение памяти под массив идентификаторов потоков.
    pthread_t *threads = malloc(sizeof(pthread_t) * threads_num);

    if (threads == NULL) {
        printf("Error: memory allocation failed!\n");
        return 1;
    }

    /*
     * Генерация массива с помощью GenerateArray
     */
    int *array = malloc(sizeof(int) * array_size);

    if (array == NULL) {
        printf("Error: memory allocation failed!\n");
        free(threads);
        return 1;
    }

    GenerateArray(array, array_size, seed);

    struct SumArgs args[threads_num];

    // Распределение элементов массива между потоками.
    uint32_t elements_per_thread = array_size / threads_num;
    uint32_t remainder = array_size % threads_num;
    uint32_t begin = 0;

    for (uint32_t i = 0; i < threads_num; i++) {
        args[i].array = array;
        args[i].begin = begin;

        uint32_t count = elements_per_thread;

        if (i < remainder) {
            count++;
        }

        args[i].end = begin + count;
        begin = args[i].end;
    }

    // Начало измерения времени вычисления суммы.
    // Генерация массива в измерение не входит.
    struct timespec start_time;
    struct timespec end_time;

    clock_gettime(CLOCK_MONOTONIC, &start_time);

    // Создание потоков для параллельного вычисления суммы.
    for (uint32_t i = 0; i < threads_num; i++) {
        if (pthread_create(&threads[i], NULL, ThreadSum, (void *)&args[i])) {
            printf("Error: pthread_create failed!\n");

            free(array);
            free(threads);
            return 1;
        }
    }

    // Ожидание завершения потоков и получение результатов.
    int total_sum = 0;

    for (uint32_t i = 0; i < threads_num; i++) {
        void *result;

        pthread_join(threads[i], &result);

        int sum = (int)(size_t)result;

        total_sum += sum;
    }

    // Завершение измерения времени.
    clock_gettime(CLOCK_MONOTONIC, &end_time);

    double time_spent = (double)(end_time.tv_sec - start_time.tv_sec)
        + (double)(end_time.tv_nsec - start_time.tv_nsec) / 1000000000.0;

    // Вывод общей суммы и времени вычисления.
    printf("Total: %d\n", total_sum);
    printf("Time: %f seconds\n", time_spent);

    // Освобождение выделенной памяти.
    free(array);
    free(threads);

    return 0;
}