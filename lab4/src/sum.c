#include "sum.h"

// Вычисление суммы элементов заданного участка массива.
int SumArray(int *array, int begin, int end) {
    int sum = 0;

    for (int i = begin; i < end; i++) {
        sum += array[i];
    }

    return sum;
}