#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

struct ThreadData{
    int k;
    int pnum;
    int mod;
    int number;
};

long long result = 1;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* calculate_factorial(void* arg){
    struct ThreadData* data = (struct ThreadData*) arg;
    long long part = 1;
    int i;

    for (i = data->number + 1; i <= data->k; i += data->pnum){
        part = (part * i) % data->mod;
    }

    pthread_mutex_lock(&mutex);
    result = (result * part) % data->mod;
    pthread_mutex_unlock(&mutex);

    return NULL;
}

int main(int argc, char* argv[]){
    int k = -1;
    int pnum = 0;
    int mod = 0;
    int i;

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-k") == 0 && i + 1 < argc)
        {
            k = atoi(argv[i + 1]);
            i++;
        }
        else if (strncmp(argv[i], "--pnum=", 7) == 0)
        {
           pnum = atoi(argv[i] + 7);
        }
        else if (strncmp(argv[i], "--mod=", 6) == 0)
        {
         mod = atoi(argv[i] + 6);
        }
    }

    if (k < 0 || pnum <= 0 || mod <= 0){
        printf("Incorrect parametr!\n");
        return 1;
    }

    pthread_t threads[pnum];
    struct ThreadData data[pnum];

    result = 1 % mod;

    // Запускаем потоки
    for (i = 0; i < pnum; i++){
        data[i].k = k;
        data[i].pnum = pnum;
        data[i].mod = mod;
        data[i].number = i;

        if (pthread_create(&threads[i], NULL, calculate_factorial, &data[i]) != 0){
            printf("ERROR creating thread\n");
            return 1;
        }
    }

    // Ждём завершения потоков
    for (i = 0; i < pnum; i++){
        if (pthread_join(threads[i], NULL) != 0){
            printf("ERROR joining thread\n");
            return 1;
        }
    }

    printf("factorial modulo = %lld\n", result);

    pthread_mutex_destroy(&mutex);

    return 0;
}