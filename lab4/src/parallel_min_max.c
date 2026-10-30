#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <getopt.h>

#include "find_min_max.h"
#include "utils.h"

//флаг "время вышло"
volatile int timeout_expired = 0;

// эта функция вызовется сама, когда придёт сигнал SIGALRM
void alarm_handler(int signal){
  timeout_expired = 1;
}

int main(int argc, char **argv) {
  int seed = -1;
  int array_size = -1;
  int pnum = -1;
  int timeout = 0; // 0 значит "таймаут не задан"
  bool with_files = false;

  while (true) {

    static struct option options[] = {{"seed", required_argument, 0, 0},
                                      {"array_size", required_argument, 0, 0},
                                      {"pnum", required_argument, 0, 0},
                                      {"by_files", no_argument, 0, 'f'},
                                      {"timeout", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "f", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0:
            seed = atoi(optarg);
            if (seed <= 0){
              printf("seed must be positive\n");
              return 1;
            }
            
            break;
          case 1:
            array_size = atoi(optarg);
            if (array_size <= 0){
              printf("array_size must be positive\n");
              return 1;
            }
            
            break;
          case 2:
            pnum = atoi(optarg);
            if (pnum <=0){
              printf("pnum must be positive\n");
              return 1;
            }
            break;
          case 3:
            with_files = true;
            break;
          case 4:
            timeout = atoi(optarg);
            if (timeout <=0){
              printf("timeout must be positive\n");
              return 1;
            }
            break;

          default:
            printf("Index %d is out of options\n", option_index);
        }
        break;
      case 'f':
        with_files = true;
        break;

      case '?':
        return 1;

      default:
        printf("getopt returned character code 0%o?\n", c);
    }
  }

  if (optind < argc) {
    printf("Has at least one no option argument\n");
    return 1;
  }

  if (seed == -1 || array_size == -1 || pnum == -1) {
    printf("Usage: %s --seed \"num\" --array_size \"num\" --pnum \"num\" [--timeout \"sec\"]\n",
           argv[0]);
    return 1;
  }

  int *array = malloc(sizeof(int) * array_size);
  
  int(*pipes)[2] = malloc(sizeof(*pipes) * pnum);

  pid_t *child_pids = malloc(sizeof(pid_t) * pnum); //тут храним PID детей

  if (array == NULL || pipes == NULL){
    perror("malloc");
    free(array);
    free(pipes);
    return 1;
  }

  GenerateArray(array, array_size, seed);
  int active_child_processes = 0;
  pid_t parent_pid = getpid();

  struct timeval start_time;
  gettimeofday(&start_time, NULL);

  // если таймаут задан, включаем будильник.
  // через timeout секунд родитель получит сигнал SIGALRM.
  if (timeout > 0){
    signal(SIGALRM, alarm_handler);
    alarm(timeout);
  }

  for (int i = 0; i < pnum; i++) {

    if (!with_files){
      if (pipe(pipes[i]) == -1){
        perror("pipe");
        return 1;
      }
    }

    pid_t child_pid = fork();

    if (child_pid >= 0) {
      active_child_processes += 1;

      if (child_pid == 0) {
        unsigned int begin = (unsigned int)(
          (unsigned long long)array_size * i / pnum
        );

        unsigned int end = (unsigned int)(
          (unsigned long long)array_size * (i + 1) / pnum
        );

        //sleep(10);

        struct MinMax local = GetMinMax(array, begin, end);

        if (with_files) {
          char filename[64];

          snprintf(filename,sizeof(filename), "result_%ld_%d.txt", (long)parent_pid, i);

          FILE *file = fopen(filename, "w");

          if (file == NULL){
            perror("fopen");
            return 1;
          }

          fprintf(file,"%d %d\n", local.min, local.max );
          fclose(file);
        } else {
          close(pipes[i][0]);

          if (write(pipes[i][1], &local, sizeof(local)) != sizeof(local)){
            perror("write");
            return 1;
          }

          close(pipes[i][1]);
        }
        return 0;
      }

      child_pids[i] = child_pid; //родитель запоминает PID ребёнка
      
      if (!with_files){
        close(pipes[i][1]);
      }

    } else {
      printf("Fork failed!\n");
      return 1;
    }
  }


  // ожидание детей без блокировки
  // Обычный wait "засыпает" и не заметит, что время вышло
  // waitpid с WNOHANG сразу возвращает 0, если ребёнок ещё работает
  int killed = 0;  //стало 1, если какого-то ребёнка убили
  int kill_sent = 0;  // стало 1, когда мы уже разослали SIGKILL

  while (active_child_processes > 0) {
    // проверяем каждого ребёнка: не закончил ли он работу
    for (int i = 0; i < pnum; i++){
      if (child_pids[i] == 0) continue; // этого уже дождались

      int status;
      pid_t result = waitpid(child_pids[i], &status, WNOHANG);

      if (result == -1){
        perror("waitpid");
        return 1;
      }
      // ребёнок завершился
      if(result > 0){
        child_pids[i] = 0;
        active_child_processes -= 1;
        // если его завершил сигнал (а не обычный return), значит, его убили
        if (WIFSIGNALED(status)){
          killed = 1;
        }
      }
    }
     // если время вышло, посылаем SIGKILL всем, кто ещё работает
    if (timeout_expired && !kill_sent){
      for (int i = 0; i < pnum; i++){
        if (child_pids[i] != 0){
          kill(child_pids[i], SIGKILL);
        }
      }
      kill_sent = 1;
    }

    usleep(1000); // маленькая пауза, чтобы цикл не грузил процессор

  }
  //если кого-то убили, правильный результат посчитать нельзя
  if (killed){
    printf("Timeout: child processes were killed, result is incomplete\n");

    // Удаляем файлы, которые успели создать дети
    if (with_files){
      for (int i = 0; i < pnum; i++){
        char filename[64];
        snprintf(filename, sizeof(filename), "result_%ld_%d.txt", (long)parent_pid, i);
        remove(filename);
      }
    }

    free(array);
    free(pipes);
    free(child_pids);
    return 1;
  }

  struct MinMax min_max;
  min_max.min = INT_MAX;
  min_max.max = INT_MIN;

  for (int i = 0; i < pnum; i++) {
    int min = INT_MAX;
    int max = INT_MIN;

    if (with_files) {
      char filename[64];

      snprintf(
        filename,
        sizeof(filename),
        "result_%ld_%d.txt",
        (long)parent_pid,
        i
      );

      FILE *file = fopen(filename, "r");

      if (file == NULL)
      {
        perror("fopen");
        return 1;
      }

      if (fscanf(file, "%d %d", &min, &max) != 2)
      {
        printf("Cannot read result from file\n");
        fclose(file);
        return 1;
      }

      fclose(file);
      remove(filename);

    } else {
      struct MinMax local;

      if (read(pipes[i][0], &local, sizeof(local)) != sizeof(local))
      {
        printf("Cannot read result from pipe\n");
        return 1;
      }

      close(pipes[i][0]);

      min = local.min;
      max = local.max;
    }

    if (min < min_max.min) min_max.min = min;
    if (max > min_max.max) min_max.max = max;
  }

  struct timeval finish_time;
  gettimeofday(&finish_time, NULL);

  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);
  free(pipes);
  free(child_pids);

  printf("Min: %d\n", min_max.min);
  printf("Max: %d\n", min_max.max);
  printf("Elapsed time: %fms\n", elapsed_time);
  fflush(NULL);
  return 0;
}