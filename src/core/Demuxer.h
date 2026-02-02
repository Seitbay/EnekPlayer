#pragma once
#include <string>
#include <cstdint>

extern "C" {
    struct AVPacket;
    struct AVStream;
}

class Demuxer {
public:
    Demuxer();
    ~Demuxer();

    bool open(const std::string& path);
    bool readPacket(AVPacket* pkt);

    int audioStreamIndex() const;
    AVStream* audioStream() const;
    int64_t durationUs() const;

private:
    struct Impl;
    Impl* impl_;  
};
