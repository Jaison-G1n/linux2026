#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main(void)
{
    int fd[2];
    if (pipe(fd) == -1) { perror("pipe"); return 1; }

    pid_t pid = fork();
    if (pid == -1) { perror("fork"); return 1; }

    if (pid == 0) {
        /* 子进程：读 */
        close(fd[1]);                 /* 关闭写端，否则 read 不会 EOF */
        char buf[128];
        ssize_t n = read(fd[0], buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            printf("子进程收到: %s\n", buf);
        }
        close(fd[0]);
        _exit(0);
    } else {
        /* 父进程：写 */
        close(fd[0]);                 /* 关闭读端 */
        const char *msg = "hello from parent";
        write(fd[1], msg, strlen(msg));
        close(fd[1]);                 /* 关闭写端，子进程才能读到 EOF */
        wait(NULL);
    }
    return 0;
}
