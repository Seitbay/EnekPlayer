#pragma once

#include <SDL.h>
#include <cstdint>

class AudioOutput {
public:
    AudioOutput();
    ~AudioOutput();

    // открыть устройство
    bool open(int sampleRate, int channels);

    // отправить PCM
    void play(const uint8_t* data, int size);

    // управление
    void pause(bool enabled);
    void clear();

    // информация
    int sampleRate() const { return sampleRate_; }
    int channels() const { return channels_; }

    int queuedSize() const;


private:
    SDL_AudioDeviceID device_;
    int sampleRate_;
    int channels_;
};
