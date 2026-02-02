#include <string>
#include <Demuxer.h>
#include <AudioDecoder.h>
#include <AudioOutput.h>
#include <AudioResampler.h>

#include "PlayerState.h"

class Player {
public:
    ~Player();

    bool open(const std::string& file);
    void play();
    void pause();
    void stop();

    PlayerState state() const;
private:
    Demuxer demuxer_;
    AudioDecoder audioDecoder_;
    AudioOutput audioOutput_;
    AudioResampler audioResampler_;

    PlayerState m_state = PlayerState::Stopped;
    std::string currentFile;

    AVPacket* packet_ = nullptr;
    AVFrame*  frame_  = nullptr;
};
