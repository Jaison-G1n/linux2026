/* sigint_demo.c - 捕获 SIGINT/SIGTERM 实现优雅退出
 * 编译：gcc -Wall -o sigint_demo sigint_demo.c
 * 运行：./sigint_demo，按 Ctrl+C 观察优雅退出
 */
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

/* 必须是 volatile sig_atomic_t：
 *  - volatile 防止编译器把它优化进寄存器，导致主循环看不到变化
 *  - sig_atomic_t 保证读写是原子的，不会被信号打断成半截
 */
static volatile sig_atomic_t g_stop = 0;

/* 信号处理函数：只做异步信号安全的事 */
static void on_signal(int signo)
{
    (void)signo;
    g_stop = 1;          /* 只设置标志位，不 printf、不 malloc */
}

int main(void)
{
    struct sigaction sa;
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;     /* 不设 SA_RESTART，让 sleep 被信号中断返回 */

    if (sigaction(SIGINT,  &sa, NULL) == -1) { perror("sigaction SIGINT");  return 1; }
    if (sigaction(SIGTERM, &sa, NULL) == -1) { perror("sigaction SIGTERM"); return 1; }

    printf("PID=%d，按 Ctrl+C 测试优雅退出...\n", getpid());

    int count = 0;
    while (!g_stop) {
        printf("工作中... %d\n", ++count);
        sleep(1);        /* 被信号中断会提前返回，不会等满 1 秒 */
    }

    printf("收到退出信号，清理资源后退出。\n");
    return 0;
}
