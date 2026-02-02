#include "AudioDecoder.h"

#include <iostream>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

AudioDecoder::AudioDecoder()
    : codecCtx_(nullptr),
      codec_(nullptr) {
}

AudioDecoder::~AudioDecoder() {
    if (codecCtx_) {
        avcodec_free_context(&codecCtx_);
        codecCtx_ = nullptr;
    }
}

bool AudioDecoder::open(AVStream* stream) {
    if (!stream) {
        std::cerr << "AudioDecoder: stream is null\n";
        return false;
    }

    // найти декодер по codec_id
    codec_ = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!codec_) {
        std::cerr << "AudioDecoder: decoder not found\n";
        return false;
    }

    // создать контекст декодера
    codecCtx_ = avcodec_alloc_context3(codec_);
    if (!codecCtx_) {
        std::cerr << "AudioDecoder: failed to alloc context\n";
        return false;
    }

    // скопировать параметры потока в контекст
    if (avcodec_parameters_to_context(codecCtx_, stream->codecpar) < 0) {
        std::cerr << "AudioDecoder: failed to copy parameters\n";
        return false;
    }

    // открыть декодер
    if (avcodec_open2(codecCtx_, codec_, nullptr) < 0) {
        std::cerr << "AudioDecoder: failed to open codec\n";
        return false;
    }

    return true;
}

bool AudioDecoder::sendPacket(AVPacket* packet) {
    if (!codecCtx_) return false;

    int ret = avcodec_send_packet(codecCtx_, packet);
    return ret >= 0;
}

bool AudioDecoder::receiveFrame(AVFrame* frame) {
    if (!codecCtx_) return false;

    int ret = avcodec_receive_frame(codecCtx_, frame);

    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
        return false;
    }

    return ret >= 0;
}

void AudioDecoder::flush() {
    if (codecCtx_) {
        avcodec_flush_buffers(codecCtx_);
    }
}

AVCodecContext* AudioDecoder::context() const {
    return codecCtx_;
}

int AudioDecoder::sampleRate() const {
    return codecCtx_ ? codecCtx_->sample_rate : 0;
}

int AudioDecoder::channels() const {
    return codecCtx_ ? codecCtx_->ch_layout.nb_channels : 0;
}
