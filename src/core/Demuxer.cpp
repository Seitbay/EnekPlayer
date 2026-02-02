#include "Demuxer.h"
#include <iostream>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}

struct Demuxer::Impl {
    AVFormatContext* formatCtx = nullptr;
    int audioStreamIndex = -1;
};

Demuxer::Demuxer()
    : impl_(new Impl()) {}

Demuxer::~Demuxer() {
    if (impl_->formatCtx) {
        avformat_close_input(&impl_->formatCtx);
    }
    delete impl_;
}

bool Demuxer::open(const std::string& path) {
    std::cout << "Demuxer::open: " << path << "\n";
    if (impl_->formatCtx) {
        avformat_close_input(&impl_->formatCtx);
        impl_->formatCtx = nullptr;
        impl_->audioStreamIndex = -1;
    }

    if (avformat_open_input(&impl_->formatCtx, path.c_str(), nullptr, nullptr) < 0) {
        return false;
    }

    if (avformat_find_stream_info(impl_->formatCtx, nullptr) < 0) {
        avformat_close_input(&impl_->formatCtx);
        return false;
    }

    for (unsigned i = 0; i < impl_->formatCtx->nb_streams; ++i) {
        if (impl_->formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) {
            impl_->audioStreamIndex = i;
            break;
        }
    }

    return impl_->audioStreamIndex >= 0;
}

bool Demuxer::readPacket(AVPacket* pkt) {
    return av_read_frame(impl_->formatCtx, pkt) >= 0;
}

int Demuxer::audioStreamIndex() const {
    return impl_->audioStreamIndex;
}

AVStream* Demuxer::audioStream() const {
    return impl_->formatCtx
        ? impl_->formatCtx->streams[impl_->audioStreamIndex]
        : nullptr;
}

int64_t Demuxer::durationUs() const {
    return impl_->formatCtx ? impl_->formatCtx->duration : 0;
}
