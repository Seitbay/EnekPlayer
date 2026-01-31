#include "AudioPlayer.h"
#include <iostream>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavutil/opt.h>
}

#include <SDL.h>

void AudioPlayer::play(const std::string& filename) {
    // ===============================
    // 1. Открываем медиафайл (контейнер)
    // ===============================
    AVFormatContext* formatCtx = nullptr;

    if (avformat_open_input(&formatCtx, filename.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "Failed to open file\n";
        return;
    }

    if (avformat_find_stream_info(formatCtx, nullptr) < 0) {
        std::cerr << "Failed to read stream info\n";
        return;
    }

    // ===============================
    // 2. Ищем аудиопоток
    // ===============================
    int audioStreamIndex = -1;
    for (unsigned i = 0; i < formatCtx->nb_streams; i++) {
        if (formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
            audioStreamIndex = i;
            break;
        }
    }

    if (audioStreamIndex == -1) {
        std::cerr << "No audio stream found\n";
        return;
    }

    // ===============================
    // 3. Открываем аудиодекодер
    // ===============================
    AVCodecParameters* codecPar =
        formatCtx->streams[audioStreamIndex]->codecpar;

    const AVCodec* codec = avcodec_find_decoder(codecPar->codec_id);
    if (!codec) {
        std::cerr << "Decoder not found\n";
        return;
    }

    AVCodecContext* codecCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecCtx, codecPar);

    if (avcodec_open2(codecCtx, codec, nullptr) < 0) {
        std::cerr << "Failed to open codec\n";
        return;
    }

    // ===============================
    // 4. Инициализация SDL (звук)
    // ===============================
    SDL_Init(SDL_INIT_AUDIO);

    SDL_AudioSpec want{}, have{};
    want.freq = codecCtx->sample_rate;      // частота дискретизации
    want.format = AUDIO_S16SYS;              // 16-bit signed
    want.channels = codecCtx->ch_layout.nb_channels; // кол-во каналов
    want.samples = 4096;
    want.callback = nullptr;                 // будем пушить звук вручную

    SDL_AudioDeviceID device = SDL_OpenAudioDevice(
        nullptr, 0, &want, &have, 0
    );

    SDL_PauseAudioDevice(device, 0); // старт воспроизведения

    // ===============================
    // 5. Resampler (FFmpeg → SDL)
    // ===============================
    SwrContext* swr = nullptr;

    AVChannelLayout out_layout;
    av_channel_layout_default(&out_layout, have.channels);

    AVChannelLayout in_layout = codecCtx->ch_layout;

    if (swr_alloc_set_opts2(
            &swr,
            &out_layout,
            AV_SAMPLE_FMT_S16,
            have.freq,
            &in_layout,
            codecCtx->sample_fmt,
            codecCtx->sample_rate,
            0,
            nullptr) < 0) {
        std::cerr << "Failed to create SwrContext\n";
        return;
    }

    if (swr_init(swr) < 0) {
        std::cerr << "Failed to init SwrContext\n";
        return;
    }


    // ===============================
    // 6. Буферы FFmpeg
    // ===============================
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();

    uint8_t* outBuffer = (uint8_t*)av_malloc(192000);

    // ===============================
    // 7. Основной цикл воспроизведения
    // ===============================
    while (av_read_frame(formatCtx, packet) >= 0) {
        if (packet->stream_index == audioStreamIndex) {
            avcodec_send_packet(codecCtx, packet);

            while (avcodec_receive_frame(codecCtx, frame) == 0) {
                int samples = swr_convert(
                    swr,
                    &outBuffer,
                    frame->nb_samples,
                    (const uint8_t**)frame->data,
                    frame->nb_samples
                );

                int dataSize = samples * have.channels * 2; // 2 байта = S16
                SDL_QueueAudio(device, outBuffer, dataSize);
            }
        }
        av_packet_unref(packet);
    }

    // ===============================
    // 8. Ждём пока звук доиграет
    // ===============================
    while (SDL_GetQueuedAudioSize(device) > 0) {
        SDL_Delay(100);
    }

    // ===============================
    // 9. Освобождение ресурсов
    // ===============================
    av_free(outBuffer);
    av_frame_free(&frame);
    av_packet_free(&packet);
    swr_free(&swr);

    SDL_CloseAudioDevice(device);
    SDL_Quit();

    avcodec_free_context(&codecCtx);
    avformat_close_input(&formatCtx);
}
