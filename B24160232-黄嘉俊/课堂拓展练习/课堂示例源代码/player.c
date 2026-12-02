// player.c - 最简单的 FFmpeg + SDL2 视频播放器
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL2/SDL.h>
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>

// 全局变量，方便错误清理（教学用，简化结构）
SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
SDL_Texture *texture = NULL;
AVFormatContext *fmt_ctx = NULL;
AVCodecContext *codec_ctx = NULL;
struct SwsContext *sws_ctx = NULL;
int video_stream_index = -1;

// 清理所有资源
void cleanup() {
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();

    if (sws_ctx) sws_freeContext(sws_ctx);
    if (codec_ctx) avcodec_free_context(&codec_ctx);
    if (fmt_ctx) avformat_close_input(&fmt_ctx);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "用法: %s <视频文件>\n", argv[0]);
        return -1;
    }

    const char *filename = argv[1];

    // --- 1. 初始化 FFmpeg 相关 ---
    // 打开文件并获取流信息
    if (avformat_open_input(&fmt_ctx, filename, NULL, NULL) != 0) {
        fprintf(stderr, "无法打开文件: %s\n", filename);
        return -1;
    }
    if (avformat_find_stream_info(fmt_ctx, NULL) < 0) {
        fprintf(stderr, "无法获取流信息\n");
        cleanup();
        return -1;
    }

    // 查找视频流
    video_stream_index = av_find_best_stream(fmt_ctx, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (video_stream_index < 0) {
        fprintf(stderr, "未找到视频流\n");
        cleanup();
        return -1;
    }

    // 查找并打开解码器
    AVCodecParameters *codecpar = fmt_ctx->streams[video_stream_index]->codecpar;
    const AVCodec *codec = avcodec_find_decoder(codecpar->codec_id);
    if (!codec) {
        fprintf(stderr, "未找到解码器\n");
        cleanup();
        return -1;
    }

    codec_ctx = avcodec_alloc_context3(codec);
    if (!codec_ctx) {
        fprintf(stderr, "无法分配解码器上下文\n");
        cleanup();
        return -1;
    }

    if (avcodec_parameters_to_context(codec_ctx, codecpar) < 0) {
        fprintf(stderr, "无法复制解码器参数\n");
        cleanup();
        return -1;
    }

    if (avcodec_open2(codec_ctx, codec, NULL) < 0) {
        fprintf(stderr, "无法打开解码器\n");
        cleanup();
        return -1;
    }

    // --- 2. 初始化 SDL2 相关 ---
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init 失败: %s\n", SDL_GetError());
        cleanup();
        return -1;
    }

    // 创建窗口（大小先按视频分辨率来，后续可以缩放）
    window = SDL_CreateWindow("FFmpeg Player",
                              SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              codec_ctx->width, codec_ctx->height,
                              SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow 失败: %s\n", SDL_GetError());
        cleanup();
        return -1;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer 失败: %s\n", SDL_GetError());
        cleanup();
        return -1;
    }

    // 创建纹理，格式固定为 YUV420P（FFmpeg 解码 H.264 最常见的输出格式）
    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_IYUV,
                                SDL_TEXTUREACCESS_STREAMING,
                                codec_ctx->width, codec_ctx->height);
    if (!texture) {
        fprintf(stderr, "SDL_CreateTexture 失败: %s\n", SDL_GetError());
        cleanup();
        return -1;
    }

    // 初始化图像转换上下文（虽然我们直接使用 YUV，但保留以备后用）
    sws_ctx = sws_getContext(codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
                             codec_ctx->width, codec_ctx->height, AV_PIX_FMT_YUV420P,
                             SWS_BILINEAR, NULL, NULL, NULL);

    // --- 3. 主循环：解码 + 渲染 ---
    AVPacket *packet = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    SDL_Event event;
    int quit = 0;

    while (!quit) {
        // 处理 SDL 事件（比如点击关闭窗口）
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                quit = 1;
            }
        }

        // 从文件读取一个 packet
        if (av_read_frame(fmt_ctx, packet) < 0) {
            break; // 文件读完了
        }

        // 只处理视频流
        if (packet->stream_index == video_stream_index) {
            // 发送 packet 到解码器
            if (avcodec_send_packet(codec_ctx, packet) < 0) {
                av_packet_unref(packet);
                continue;
            }

            // 从解码器接收解码后的 frame
            while (avcodec_receive_frame(codec_ctx, frame) == 0) {
                // 直接将解码器的 YUV 数据更新到 SDL 纹理
                SDL_UpdateYUVTexture(texture, NULL,
                                     frame->data[0], frame->linesize[0], // Y
                                     frame->data[1], frame->linesize[1], // U
                                     frame->data[2], frame->linesize[2]);// V

                // 清空渲染器，拷贝纹理，呈现
                SDL_RenderClear(renderer);
                SDL_RenderCopy(renderer, texture, NULL, NULL);
                SDL_RenderPresent(renderer);
            }
        }
        av_packet_unref(packet);
    }

    // --- 4. 清理 ---
    av_packet_free(&packet);
    av_frame_free(&frame);
    cleanup();
    printf("播放结束\n");
    return 0;
}
