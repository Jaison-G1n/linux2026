// probe.c
#include <stdio.h>
#include <libavformat/avformat.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "用法: %s <视频文件>\n", argv[0]);
        return -1;
    }

    AVFormatContext *fmt_ctx = NULL;

    // 1. 打开输入文件，读取头部信息
    if (avformat_open_input(&fmt_ctx, argv[1], NULL, NULL) != 0) {
        fprintf(stderr, "无法打开文件: %s\n", argv[1]);
        return -1;
    }

    // 2. 读取流信息，获取更详细的参数
    if (avformat_find_stream_info(fmt_ctx, NULL) < 0) {
        fprintf(stderr, "无法获取流信息\n");
        avformat_close_input(&fmt_ctx);
        return -1;
    }

    // 3. av_dump_format 是一个很方便的调试函数，可以直接打印完整信息
    av_dump_format(fmt_ctx, 0, argv[1], 0);

    // 4. 清理资源
    avformat_close_input(&fmt_ctx);
    return 0;
}
