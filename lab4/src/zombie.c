#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(){

    // Создаём 3 дочерних процесса
    for (int i = 0; i < 3; i++){
        pid_t pid = fork();

        if (pid == 0){
            // Это ребёнок: он сразу завершается
            printf("Child %d (PID %d) finished\n", i, getpid());
            return 0;
        }
    }

    // Дальше работает только родитель
    printf("Parent PID %d: children finished, but I do NOT call wait()\n", getpid());
    printf("Look at processes with: ps -o pid,ppid,stat,cmd -C zombie\n");

    // 20 секунд родитель спит и не вызывает wait, дети становятся зомби
    sleep(20);

    // Теперь родитель забирает статус завершения детей
    printf("Parent: calling wait() for each child\n");
    for (int i = 0; i < 3; i++){
        wait(NULL);
    }
    printf("Parent: zombies are gone, sleeping 20 more seconds\n");
    sleep(20);
    return 0;
}