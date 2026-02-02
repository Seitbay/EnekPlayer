#pragma once

extern "C" {
    struct AVCodecContext;
    struct AVCodec;
    struct AVStream;
    struct AVPacket;
    struct AVFrame;
}

class AudioDecoder {
public:
    AudioDecoder();
    ~AudioDecoder();

    bool open(AVStream* stream);

    bool sendPacket(AVPacket* packet);

    bool receiveFrame(AVFrame* frame);

    // очистить внутренние буферы (нужно для seek)
    void flush();
    
    int sampleRate() const;
    int channels() const;


    AVCodecContext* context() const;

private:
    AVCodecContext* codecCtx_;
    const AVCodec* codec_;
};
