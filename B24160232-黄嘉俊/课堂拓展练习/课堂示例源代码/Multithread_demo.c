/* demo.c */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define THREAD_NUM 4
#define LOOP       1000000

long counter = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void *worker(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < LOOP; i++) {
        pthread_mutex_lock(&lock);
        counter++;
        pthread_mutex_unlock(&lock);
    }
    printf("thread %d done, counter=%ld\n", id, counter);
    return NULL;
}

int main(void)
{
    pthread_t tids[THREAD_NUM];
    int ids[THREAD_NUM];

    for (int i = 0; i < THREAD_NUM; i++) {
        ids[i] = i;
        if (pthread_create(&tids[i], NULL, worker, &ids[i]) != 0) {
            perror("pthread_create");
            exit(1);
        }
    }

    for (int i = 0; i < THREAD_NUM; i++)
        pthread_join(tids[i], NULL);

    printf("final counter = %ld (expected %d)\n",
           counter, THREAD_NUM * LOOP);
    return 0;
}
