#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

void* thread_one(void* arg){
    printf("Thread 1: locking mutex1\n");

    pthread_mutex_lock(&mutex1);

    // Даём второму потоку время захватить mutex2
    sleep(1);

    printf("Thread 1: waiting for mutex2\n");

    pthread_mutex_lock(&mutex2);

    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);

    return NULL;
}

void* thread_two(void* arg)
{
    printf("Thread 2: locking mutex2\n");

    pthread_mutex_lock(&mutex2);

    printf("Thread 2: mutex2 locked\n");

    // Даём первому потоку время захватить mutex1
    sleep(1);

    printf("Thread 2: waiting for mutex1\n");

    pthread_mutex_lock(&mutex1);

    printf("Thread 2: mutex1 locked\n");

    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);

    return NULL;
}

int main(){
    pthread_t thread1;
    pthread_t thread2;

    pthread_create(&thread1, NULL, thread_one, NULL);
    pthread_create(&thread2, NULL, thread_two, NULL);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    pthread_mutex_destroy(&mutex1);
    pthread_mutex_destroy(&mutex2);

    printf("Program finished\n");

    return 0;
}