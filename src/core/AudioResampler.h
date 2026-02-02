#pragma once

#include <cstdint>

extern "C" {
    struct AVFrame;
    struct AVCodecContext;
    struct SwrContext;
}

class AudioResampler {
public:
    AudioResampler();
    ~AudioResampler();

    // настройка ресемплера
    bool open(const AVCodecContext* decoderCtx,
              int outSampleRate,
              int outChannels);

    // преобразовать frame -> PCM
    int convert(AVFrame* frame, uint8_t** outBuffer);

private:
    SwrContext* swr_;
    uint8_t* buffer_;
    int bufferSize_;
};
