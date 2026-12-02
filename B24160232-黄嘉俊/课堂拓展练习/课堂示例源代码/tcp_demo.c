/* tcp_demo.c - TCP 通信演示：服务器 / 客户机 二合一
 * 编译：gcc -Wall -o tcp_demo tcp_demo.c
 * 运行：开两个终端，各运行一份，一份选 1（服务器），一份选 2（客户机）
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define DEFAULT_IP   "127.0.0.1"
#define DEFAULT_PORT 8888
#define BUF_SIZE     1024

/* 交互式读取一行；直接回车则使用默认值 */
static void prompt_input(const char *prompt, const char *defval,
                         char *out, size_t outlen)
{
    char line[256];
    printf("%s [默认 %s]: ", prompt, defval);
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL) {
        snprintf(out, outlen, "%s", defval);
        return;
    }
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0')
        snprintf(out, outlen, "%s", defval);
    else
        snprintf(out, outlen, "%s", line);
}

/* ---------------- 服务器逻辑 ---------------- */
static int run_server(const char *ip, int port)
{
    /* 1. 创建 socket */
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) { perror("socket"); return 1; }

    /* 2. 允许地址复用，避免重启时 bind 失败 */
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    /* 3. 绑定 IP:端口 */
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons((uint16_t)port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        fprintf(stderr, "无效 IP: %s\n", ip);
        close(listen_fd);
        return 1;
    }
    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(listen_fd);
        return 1;
    }

    /* 4. 监听 */
    if (listen(listen_fd, 5) < 0) {
        perror("listen");
        close(listen_fd);
        return 1;
    }
    printf("[服务器] 监听 %s:%d，等待客户端连接...\n", ip, port);

    /* 5. 接受一个连接 */
    struct sockaddr_in cli;
    socklen_t cli_len = sizeof(cli);
    int conn_fd = accept(listen_fd, (struct sockaddr *)&cli, &cli_len);
    if (conn_fd < 0) {
        perror("accept");
        close(listen_fd);
        return 1;
    }

    char cli_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &cli.sin_addr, cli_ip, sizeof(cli_ip));
    printf("[服务器] 客户端已连接: %s:%d\n",
           cli_ip, ntohs(cli.sin_port));

    /* 6. 收发循环：收到什么就回发什么 */
    char buf[BUF_SIZE];
    for (;;) {
        ssize_t n = recv(conn_fd, buf, sizeof(buf) - 1, 0);
        if (n < 0) { perror("recv"); break; }
        if (n == 0) { printf("[服务器] 客户端断开连接\n"); break; }
        buf[n] = '\0';
        printf("[服务器] 收到: %s\n", buf);

        if (send(conn_fd, buf, (size_t)n, 0) < 0) {
            perror("send");
            break;
        }
    }

    close(conn_fd);
    close(listen_fd);
    return 0;
}

/* ---------------- 客户机逻辑 ---------------- */
static int run_client(const char *ip, int port)
{
    /* 1. 创建 socket */
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    /* 2. 填写服务器地址 */
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons((uint16_t)port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        fprintf(stderr, "无效 IP: %s\n", ip);
        close(fd);
        return 1;
    }

    /* 3. 连接服务器 */
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return 1;
    }
    printf("[客户机] 已连接服务器 %s:%d\n", ip, port);
    printf("[客户机] 输入消息发送，输入 quit 退出\n");

    /* 4. 收发循环：从标准输入读一行，发出去，再收回显 */
    char buf[BUF_SIZE];
    for (;;) {
        printf("> ");
        fflush(stdout);
        if (fgets(buf, sizeof(buf), stdin) == NULL) break;
        buf[strcspn(buf, "\r\n")] = '\0';

        if (strcmp(buf, "quit") == 0) break;
        if (buf[0] == '\0') continue;

        if (send(fd, buf, strlen(buf), 0) < 0) { perror("send"); break; }

        ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
        if (n < 0) { perror("recv"); break; }
        if (n == 0) { printf("[客户机] 服务器断开连接\n"); break; }
        buf[n] = '\0';
        printf("[客户机] 收到回显: %s\n", buf);
    }

    close(fd);
    return 0;
}

/* ---------------- 主程序：先选模式，再配 IP/端口 ---------------- */
int main(void)
{
    char choice[16];
    char ip[64];
    char port_str[16];

    printf("=================================\n");
    printf("        TCP 通信演示程序\n");
    printf("=================================\n");
    printf("请选择工作模式：\n");
    printf("  1. 服务器 (Server)\n");
    printf("  2. 客户机 (Client)\n");
    printf("请输入选择 [默认 1]: ");
    fflush(stdout);

    if (fgets(choice, sizeof(choice), stdin) == NULL) return 1;
    choice[strcspn(choice, "\r\n")] = '\0';
    int mode = (choice[0] == '2') ? 2 : 1;

    /* 有默认值：直接回车即用默认 */
    prompt_input("请输入 IP 地址", DEFAULT_IP, ip, sizeof(ip));
    prompt_input("请输入端口",   "8888",     port_str, sizeof(port_str));

    int port = atoi(port_str);
    if (port <= 0 || port > 65535) {
        fprintf(stderr, "无效端口: %s\n", port_str);
        return 1;
    }

    if (mode == 1)
        return run_server(ip, port);
    else
        return run_client(ip, port);
}
