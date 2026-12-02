/* shm_demo.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>

typedef struct {
    sem_t sem;          /* 同步用：通知数据已就绪 */
    char  msg[256];     /* 共享数据 */
} shared_t;

int main(void)
{
    shared_t *shm = mmap(NULL, sizeof(shared_t),
                         PROT_READ | PROT_WRITE,
                         MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shm == MAP_FAILED) { perror("mmap"); return 1; }

    /* pshared=1 表示进程间共享，初值 0 */
    if (sem_init(&shm->sem, 1, 0) == -1) { perror("sem_init"); return 1; }

    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return 1; }

    if (pid == 0) {
        /* 子进程：等信号量，再读共享内存 */
        sem_wait(&shm->sem);
        printf("子进程读到: %s\n", shm->msg);
        _exit(0);
    } else {
        /* 父进程：写共享内存，再 post 通知子进程 */
        strcpy(shm->msg, "shared memory message");
        sem_post(&shm->sem);
        wait(NULL);
        sem_destroy(&shm->sem);
        munmap(shm, sizeof(shared_t));
    }
    return 0;
}
