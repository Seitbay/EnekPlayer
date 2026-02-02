#include "AudioResampler.h"

#include <iostream>
#include <cstring>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavutil/channel_layout.h>
#include <libavutil/samplefmt.h>
}

AudioResampler::AudioResampler()
    : swr_(nullptr),
      buffer_(nullptr),
      bufferSize_(0) {
}

AudioResampler::~AudioResampler() {
    if (buffer_) {
        av_free(buffer_);
    }
    if (swr_) {
        swr_free(&swr_);
    }
}

bool AudioResampler::open(const AVCodecContext* decoderCtx,
                          int outSampleRate,
                          int outChannels) {
    if (!decoderCtx) return false;

    // выходной layout
    AVChannelLayout outLayout;
    av_channel_layout_default(&outLayout, outChannels);

    // входной layout
    AVChannelLayout inLayout = decoderCtx->ch_layout;

    // создаём SwrContext
    if (swr_alloc_set_opts2(
            &swr_,
            &outLayout,
            AV_SAMPLE_FMT_S16, // also s32 flt dbl can be used
            outSampleRate,
            &inLayout,
            decoderCtx->sample_fmt,
            decoderCtx->sample_rate,
            0,
            nullptr) < 0) {
        std::cerr << "AudioResampler: failed to alloc swr\n";
        return false;
    }

    if (swr_init(swr_) < 0) {
        std::cerr << "AudioResampler: failed to init swr\n";
        return false;
    }

    return true;
}

int AudioResampler::convert(AVFrame* frame, uint8_t** outBuffer) {
    if (!swr_ || !frame) return 0;

    // считаем, сколько сэмплов будет на выходе
    int outSamples = av_rescale_rnd(
        swr_get_delay(swr_, frame->sample_rate) + frame->nb_samples,
        frame->sample_rate,
        frame->sample_rate,
        AV_ROUND_UP);

    int neededSize =
        outSamples * frame->ch_layout.nb_channels * sizeof(int16_t);

    // если буфера не хватает — реаллоцируем
    if (neededSize > bufferSize_) {
        buffer_ = (uint8_t*)av_realloc(buffer_, neededSize);
        bufferSize_ = neededSize;
    }

    uint8_t* out[] = { buffer_ };

    int samplesConverted = swr_convert(
        swr_,
        out,
        outSamples,
        (const uint8_t**)frame->data,
        frame->nb_samples);

    if (samplesConverted < 0) {
        return 0;
    }

    *outBuffer = buffer_;
    return samplesConverted * frame->ch_layout.nb_channels * sizeof(int16_t);
}
